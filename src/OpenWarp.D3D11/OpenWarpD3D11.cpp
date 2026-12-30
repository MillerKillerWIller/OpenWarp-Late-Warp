// OpenWarp.D3D11 - late-stage 2D reprojection hook DLL (D3D11 / DXGI).
//
// Lifecycle:
//   DllMain only disables thread notifications and starts a worker thread. All heavy work
//   (shared memory, MinHook, dummy device, shader compilation) happens on that worker.
//   No lock-taking cleanup runs in DllMain; the OS reclaims resources at process exit.
//
// Frame path:
//   Present / Present1 -> read config (seqlock), sample helper ring buffer for
//   [prevPresentReturn + FrameStartOffsetMs, presentEntry], copy/resolve backbuffer into a
//   DEFAULT texture with SRV, draw fullscreen warp triangle, restore all touched D3D11 state,
//   call original Present, publish telemetry (seqlock + frameId).
//   ResizeBuffers / ResizeBuffers1 release cached copy resources before calling the original.

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>

#include "OpenWarpShared.h"
#include "MinHook.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "user32.lib")

using Microsoft::WRL::ComPtr;
using namespace OpenWarp;

namespace {

constexpr uintptr_t kVtblIndexPresent = 8;
constexpr uintptr_t kVtblIndexResizeBuffers = 13;
constexpr uintptr_t kVtblIndexPresent1 = 22;
constexpr uintptr_t kVtblIndexResizeBuffers1 = 39; // verified against dxgi1_4.h IDXGISwapChain3Vtbl

constexpr UINT kMaxRtvs = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;

using PFN_Present = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using PFN_Present1 = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
using PFN_ResizeBuffers = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
using PFN_ResizeBuffers1 = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT, const UINT*, IUnknown* const*);

PFN_Present g_originalPresent = nullptr;
PFN_Present1 g_originalPresent1 = nullptr;
PFN_ResizeBuffers g_originalResizeBuffers = nullptr;
PFN_ResizeBuffers1 g_originalResizeBuffers1 = nullptr;

std::atomic<bool> g_hookActive{false};

const char kWarpHlsl[] = R"(
cbuffer WarpCB : register(b0)
{
    float2 gUvShift;
    uint gEdgeMode;
    uint gPadding;
};

struct VSOut
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD0;
};

VSOut VSMain(uint vid : SV_VertexID)
{
    VSOut o;
    // Fullscreen triangle: uv (0,0) top-left, (1,1) bottom-right in D3D texture space.
    float2 uv = float2((vid << 1) & 2, vid & 2);
    o.uv = uv;
    o.pos = float4(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f, 0.0f, 1.0f);
    return o;
}

Texture2D gSource : register(t0);
SamplerState gLinearClamp : register(s0);

float4 PSMain(VSOut i) : SV_TARGET
{
    // sampleUV = screenUV + shiftUV. Positive X shift samples from the right and therefore
    // moves the image content to the left (mouse right => image left).
    float2 uv = i.uv + gUvShift;
    if (gEdgeMode == 1u)
    {
        // Mirror: reflect outside [0,1] repeatedly (works for negative and >1 coordinates).
        float2 a = abs(uv);
        float2 f = fmod(a, 2.0f);
        uv = lerp(f, 2.0f - f, step(1.0f, f));
    }
    else if (gEdgeMode == 2u)
    {
        // FadeToBlack: pixels whose source coordinate falls outside the frame become black.
        if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f)
        {
            return float4(0.0f, 0.0f, 0.0f, 1.0f);
        }
        uv = saturate(uv);
    }
    else
    {
        // Clamp: edge pixels are stretched.
        uv = saturate(uv);
    }
    return gSource.Sample(gLinearClamp, uv);
}
)";

struct alignas(16) WarpConstants {
    float uvShiftX;
    float uvShiftY;
    uint32_t edgeMode;
    uint32_t padding;
};

struct DevicePipeline {
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11Buffer> cb;
    ComPtr<ID3D11SamplerState> sampler;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11DepthStencilState> depth;
    bool valid = false;
    uint32_t initError = ErrNone;
};

struct SwapChainState {
    // GPU resources. Only DEFAULT copy texture + SRV; never hold a backbuffer reference between frames.
    ComPtr<ID3D11Texture2D> copyTex;
    ComPtr<ID3D11ShaderResourceView> copySrv;
    UINT copyWidth = 0;
    UINT copyHeight = 0;
    DXGI_FORMAT copyFormat = DXGI_FORMAT_UNKNOWN;

    // Timing state (QPC ticks).
    uint64_t prevPresentEntry = 0;
    uint64_t prevPresentReturn = 0;
    uint64_t prevTelemetryReturn = 0;

    // Runtime toggle/config tracking.
    uint64_t lastConfigUpdateCounter = 0;
    bool runtimeEnabled = true;
    bool hotkeyWasDown = false;

    HWND hwnd = nullptr;
};

struct PresentCall {
    IDXGISwapChain* swapChain = nullptr;
    uint64_t entryQpc = 0;
    uint64_t frameStartQpc = 0;
    uint64_t warpBeginQpc = 0;
    uint64_t warpEndQpc = 0;

    double presentPreMs = 0.0;
    double frameTimeMs = 0.0;
    float uvShiftX = 0.0f;
    float uvShiftY = 0.0f;
    float warpSubmitMs = 0.0f;
    float inputSampleAgeMs = 0.0f;
    float frameStartOffsetMs = 0.0f;

    int32_t rawDx = 0;
    int32_t rawDy = 0;
    int32_t appliedShiftX = 0;
    int32_t appliedShiftY = 0;
    uint32_t inputSampleCount = 0;
    uint64_t inputWriteCount = 0;
    uint64_t lastInputTimestamp = 0;

    uint32_t flags = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t format = 0;
    uint32_t errorCode = ErrNone;
    uint32_t warningCode = WarnNone;
};

struct SavedD3D11State {
    ComPtr<ID3D11InputLayout> inputLayout;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11HullShader> hs;
    ComPtr<ID3D11DomainShader> ds;
    ComPtr<ID3D11GeometryShader> gs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11Buffer> vsCb;
    ComPtr<ID3D11Buffer> psCb;
    ComPtr<ID3D11ShaderResourceView> psSrv;
    ComPtr<ID3D11SamplerState> psSampler;
    ComPtr<ID3D11RasterizerState> rs;
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]{};
    UINT viewportCount = 0;
    ComPtr<ID3D11RenderTargetView> rtvs[kMaxRtvs];
    ComPtr<ID3D11DepthStencilView> dsv;
    ComPtr<ID3D11BlendState> blend;
    FLOAT blendFactor[4]{};
    UINT sampleMask = 0;
    ComPtr<ID3D11DepthStencilState> depthState;
    UINT stencilRef = 0;
};

void DebugLog(const wchar_t* message) {
    OutputDebugStringW(L"[OpenWarp.D3D11] ");
    OutputDebugStringW(message);
    OutputDebugStringW(L"\n");
}

bool IsHdrFormat(DXGI_FORMAT format) noexcept {
    switch (format) {
    case DXGI_FORMAT_R10G10B10A2_UNORM:
    case DXGI_FORMAT_R16G16B16A16_FLOAT:
    case DXGI_FORMAT_R9G9B9E5_SHAREDEXP:
    case DXGI_FORMAT_R10G10B10_XR_BIAS_A2_UNORM:
    case DXGI_FORMAT_R16G16B16A16_UNORM:
        return true;
    default:
        return false;
    }
}

bool CompileShader(const char* entryPoint, const char* target, ComPtr<ID3DBlob>& blob, std::string& errorText) {
    ComPtr<ID3DBlob> errors;
    const HRESULT hr = D3DCompile(kWarpHlsl, std::strlen(kWarpHlsl), "OpenWarpWarp.hlsl", nullptr, nullptr,
        entryPoint, target, D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &blob, &errors);
    if (FAILED(hr)) {
        errorText = "D3DCompile(";
        errorText += entryPoint;
        errorText += ") failed hr=0x";
        char buf[32]{};
        sprintf_s(buf, "%08lX", static_cast<unsigned long>(hr));
        errorText += buf;
        if (errors && errors->GetBufferPointer()) {
            errorText += ": ";
            errorText.append(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize());
        }
        return false;
    }
    return true;
}

bool IsWindowFocused(HWND hwnd) noexcept {
    if (!hwnd || !IsWindow(hwnd)) return false;
    const HWND fg = GetForegroundWindow();
    if (!fg) return false;
    if (fg == hwnd) return true;
    const HWND rootHwnd = GetAncestor(hwnd, GA_ROOT);
    const HWND rootFg = GetAncestor(fg, GA_ROOT);
    return rootHwnd != nullptr && rootFg != nullptr && rootHwnd == rootFg;
}

void SaveD3D11State(ID3D11DeviceContext* ctx, SavedD3D11State& s) {
    ctx->IAGetInputLayout(s.inputLayout.GetAddressOf());
    ctx->IAGetPrimitiveTopology(&s.topology);
    ctx->VSGetShader(s.vs.GetAddressOf(), nullptr, nullptr);
    ctx->HSGetShader(s.hs.GetAddressOf(), nullptr, nullptr);
    ctx->DSGetShader(s.ds.GetAddressOf(), nullptr, nullptr);
    ctx->GSGetShader(s.gs.GetAddressOf(), nullptr, nullptr);
    ctx->PSGetShader(s.ps.GetAddressOf(), nullptr, nullptr);
    ctx->VSGetConstantBuffers(0, 1, s.vsCb.GetAddressOf());
    ctx->PSGetConstantBuffers(0, 1, s.psCb.GetAddressOf());
    ctx->PSGetShaderResources(0, 1, s.psSrv.GetAddressOf());
    ctx->PSGetSamplers(0, 1, s.psSampler.GetAddressOf());
    ctx->RSGetState(s.rs.GetAddressOf());
    s.viewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetViewports(&s.viewportCount, s.viewports);

    ID3D11RenderTargetView* rawRtvs[kMaxRtvs] = {};
    ID3D11DepthStencilView* rawDsv = nullptr;
    ctx->OMGetRenderTargets(kMaxRtvs, rawRtvs, &rawDsv);
    for (UINT i = 0; i < kMaxRtvs; ++i) s.rtvs[i].Attach(rawRtvs[i]);
    s.dsv.Attach(rawDsv);
    ctx->OMGetBlendState(s.blend.GetAddressOf(), s.blendFactor, &s.sampleMask);
    ctx->OMGetDepthStencilState(s.depthState.GetAddressOf(), &s.stencilRef);
}

void RestoreD3D11State(ID3D11DeviceContext* ctx, SavedD3D11State& s) {
    ID3D11RenderTargetView* rawRtvs[kMaxRtvs] = {};
    for (UINT i = 0; i < kMaxRtvs; ++i) rawRtvs[i] = s.rtvs[i].Get();
    ctx->OMSetRenderTargets(kMaxRtvs, rawRtvs, s.dsv.Get());
    ctx->OMSetBlendState(s.blend.Get(), s.blendFactor, s.sampleMask);
    ctx->OMSetDepthStencilState(s.depthState.Get(), s.stencilRef);
    ctx->RSSetState(s.rs.Get());
    ctx->RSSetViewports(s.viewportCount, s.viewportCount > 0 ? s.viewports : nullptr);

    ID3D11ShaderResourceView* srv = s.psSrv.Get();
    ID3D11SamplerState* sampler = s.psSampler.Get();
    ID3D11Buffer* psCb = s.psCb.Get();
    ID3D11Buffer* vsCb = s.vsCb.Get();
    ctx->PSSetShaderResources(0, 1, &srv);
    ctx->PSSetSamplers(0, 1, &sampler);
    ctx->PSSetConstantBuffers(0, 1, &psCb);
    ctx->VSSetConstantBuffers(0, 1, &vsCb);
    ctx->PSSetShader(s.ps.Get(), nullptr, 0);
    ctx->GSSetShader(s.gs.Get(), nullptr, 0);
    ctx->DSSetShader(s.ds.Get(), nullptr, 0);
    ctx->HSSetShader(s.hs.Get(), nullptr, 0);
    ctx->VSSetShader(s.vs.Get(), nullptr, 0);
    ctx->IASetPrimitiveTopology(s.topology);
    ctx->IASetInputLayout(s.inputLayout.Get());
}

class HookManager {
public:
    void Initialize();
    void DisableAllHooks();

    void BeforePresent(IDXGISwapChain* swapChain, PresentCall& call);
    void AfterPresent(const PresentCall& call);
    void BeforeResize(IDXGISwapChain* swapChain);

    bool IsHooked() const noexcept { return m_hookReady.load(std::memory_order_acquire); }

private:
    bool OpenSharedMappings();
    void WriteInitTelemetry(uint32_t hookState, uint32_t errorCode, uint32_t warningCode);
    void WriteErrorTelemetry(uint32_t hookState, uint32_t errorCode, uint32_t warningCode);
    bool InstallHooks();
    void EnsureInputMap(uint64_t nowQpc);
    DevicePipeline* GetOrCreatePipeline(ID3D11Device* device, uint32_t& errorCode);
    bool WarpBackbuffer(SwapChainState& st, ID3D11Device* device, ID3D11DeviceContext* ctx, ID3D11Texture2D* backbuffer,
        const D3D11_TEXTURE2D_DESC& bd, const OpenWarpConfig& cfg, PresentCall& call, DevicePipeline& pipeline);

    std::mutex m_mutex;
    std::unordered_map<IDXGISwapChain*, SwapChainState> m_swapStates;
    std::unordered_map<ID3D11Device*, DevicePipeline> m_pipelines;

    HANDLE m_configMap = nullptr;
    HANDLE m_telemetryMap = nullptr;
    HANDLE m_inputMap = nullptr;
    OpenWarpConfig* m_config = nullptr;
    OpenWarpTelemetry* m_telemetry = nullptr;
    const OpenWarpInputBuffer* m_input = nullptr;

    OpenWarpConfig m_lastGoodConfig{};
    bool m_shutdown = false;
    uint32_t m_pid = 0;
    uint64_t m_qpcFreq = 1;
    uint64_t m_frameCounter = 0;
    uint64_t m_lastInputOpenAttemptQpc = 0;

    std::atomic<bool> m_hookReady{false};
    std::atomic<bool> m_minHookInitialized{false};
    bool m_ownsMinHook = false;
    bool m_createdPresent = false;
    bool m_createdPresent1 = false;
    bool m_createdResizeBuffers = false;
    bool m_createdResizeBuffers1 = false;
    bool m_present1HookAvailable = true;
    bool m_resizeBuffers1HookAvailable = true;
};

HookManager g_manager;

// ---------------------------------------------------------------------------
// Shared memory
// ---------------------------------------------------------------------------

bool HookManager::OpenSharedMappings() {
    // Config: create if the UI has not done so yet; preserve a valid existing config.
    m_configMap = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(OpenWarpConfig), OPENWARP_CONFIG_MAP_NAME);
    if (!m_configMap) return false;
    const bool configExisted = (GetLastError() == ERROR_ALREADY_EXISTS);
    m_config = static_cast<OpenWarpConfig*>(MapViewOfFile(m_configMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(OpenWarpConfig)));
    if (!m_config) return false;

    OpenWarpConfig probe{};
    const bool configValid = configExisted && OpenWarpReadSeqlock(m_config, &probe);
    if (configValid) {
        m_lastGoodConfig = OpenWarpSanitizeConfig(probe);
    } else {
        // Initialize through the seqlock so a concurrently starting UI never sees a torn config.
        const OpenWarpConfig def = OpenWarpMakeDefaultConfig();
        const uint64_t prevSeq = OpenWarpSeqlockStartWrite(m_config);
        m_config->magic = def.magic;
        m_config->version = def.version;
        m_config->structSize = def.structSize;
        m_config->headerReserved = def.headerReserved;
        m_config->updateCounter = def.updateCounter;
        m_config->enabled = def.enabled;
        m_config->toggleHotkeyVK = def.toggleHotkeyVK;
        m_config->frameStartOffsetMs = def.frameStartOffsetMs;
        m_config->mouseSensitivityScaleX = def.mouseSensitivityScaleX;
        m_config->mouseSensitivityScaleY = def.mouseSensitivityScaleY;
        m_config->edgeMode = def.edgeMode;
        m_config->maxShiftPixelsX = def.maxShiftPixelsX;
        m_config->maxShiftPixelsY = def.maxShiftPixelsY;
        m_config->invertY = def.invertY;
        m_config->autoPauseOnCursorVisible = def.autoPauseOnCursorVisible;
        m_config->autoPauseOnFocusLost = def.autoPauseOnFocusLost;
        OpenWarpSeqlockEndWrite(m_config, prevSeq);
        m_lastGoodConfig = def;
    }

    // Telemetry: always reset for the newly injected process.
    m_telemetryMap = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(OpenWarpTelemetry), OPENWARP_TELEMETRY_MAP_NAME);
    if (!m_telemetryMap) return false;
    m_telemetry = static_cast<OpenWarpTelemetry*>(MapViewOfFile(m_telemetryMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(OpenWarpTelemetry)));
    if (!m_telemetry) return false;

    // Recover a stale odd sequence from a previous process, then publish fresh header/static data.
    const uint64_t prevSeq = OpenWarpSeqlockStartWrite(m_telemetry);
    m_telemetry->magic = OPENWARP_SHARED_MAGIC;
    m_telemetry->version = OPENWARP_SHARED_VERSION;
    m_telemetry->structSize = sizeof(OpenWarpTelemetry);
    m_telemetry->headerReserved = 0;
    m_telemetry->frameId = 0;
    m_telemetry->apiType = ApiD3D11;
    m_telemetry->currentProcessId = m_pid;
    m_telemetry->hookState = HookInitializing;
    m_telemetry->backbufferFormat = 0;
    m_telemetry->lastErrorCode = ErrNone;
    m_telemetry->lastWarningCode = WarnNone;
    OpenWarpSeqlockEndWrite(m_telemetry, prevSeq);
    return true;
}

void HookManager::WriteInitTelemetry(uint32_t hookState, uint32_t errorCode, uint32_t warningCode) {
    if (!m_telemetry) return;
    const uint64_t prev = OpenWarpSeqlockStartWrite(m_telemetry);
    m_telemetry->hookState = hookState;
    m_telemetry->lastErrorCode = errorCode;
    m_telemetry->lastWarningCode = warningCode;
    m_telemetry->apiType = ApiD3D11;
    m_telemetry->currentProcessId = m_pid;
    m_telemetry->flags = 0;
    OpenWarpSeqlockEndWrite(m_telemetry, prev);
}

void HookManager::WriteErrorTelemetry(uint32_t hookState, uint32_t errorCode, uint32_t warningCode) {
    std::lock_guard<std::mutex> lock(m_mutex);
    WriteInitTelemetry(hookState, errorCode, warningCode);
}

// ---------------------------------------------------------------------------
// MinHook installation
// ---------------------------------------------------------------------------

HRESULT STDMETHODCALLTYPE HookedPresent(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags) {
    PresentCall call{};
    g_manager.BeforePresent(swapChain, call);
    const HRESULT hr = g_originalPresent(swapChain, syncInterval, flags);
    g_manager.AfterPresent(call);
    return hr;
}

HRESULT STDMETHODCALLTYPE HookedPresent1(IDXGISwapChain1* swapChain, UINT syncInterval, UINT presentFlags, const DXGI_PRESENT_PARAMETERS* params) {
    PresentCall call{};
    g_manager.BeforePresent(swapChain, call);
    const HRESULT hr = g_originalPresent1(swapChain, syncInterval, presentFlags, params);
    g_manager.AfterPresent(call);
    return hr;
}

HRESULT STDMETHODCALLTYPE HookedResizeBuffers(IDXGISwapChain* swapChain, UINT bufferCount, UINT width, UINT height, DXGI_FORMAT format, UINT swapChainFlags) {
    g_manager.BeforeResize(swapChain);
    return g_originalResizeBuffers(swapChain, bufferCount, width, height, format, swapChainFlags);
}

HRESULT STDMETHODCALLTYPE HookedResizeBuffers1(IDXGISwapChain3* swapChain, UINT bufferCount, UINT width, UINT height, DXGI_FORMAT format, UINT swapChainFlags, const UINT* creationNodeMask, IUnknown* const* presentQueue) {
    g_manager.BeforeResize(swapChain);
    return g_originalResizeBuffers1(swapChain, bufferCount, width, height, format, swapChainFlags, creationNodeMask, presentQueue);
}

bool HookManager::InstallHooks() {
    // Initialize MinHook (if another module already initialized it, share that instance).
    MH_STATUS mh = MH_Initialize();
    if (mh == MH_OK) {
        m_ownsMinHook = true;
    } else if (mh == MH_ERROR_ALREADY_INITIALIZED) {
        m_ownsMinHook = false;
    } else {
        return false;
    }
    m_minHookInitialized.store(true, std::memory_order_release);

    // Hidden dummy window and device to obtain IDXGISwapChain vtable entries.
    HWND dummyHwnd = CreateWindowExW(0, L"STATIC", L"OpenWarpDummyWindow", WS_OVERLAPPEDWINDOW, 0, 0, 8, 8, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!dummyHwnd) return false;

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Width = 8;
    sd.BufferDesc.Height = 8;
    sd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = dummyHwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    ComPtr<ID3D11Device> dummyDevice;
    ComPtr<ID3D11DeviceContext> dummyContext;
    ComPtr<IDXGISwapChain> dummySwap;
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
        levels, 2, D3D11_SDK_VERSION, &sd, &dummySwap, &dummyDevice, nullptr, &dummyContext);
    if (FAILED(hr) || !dummySwap) {
        DestroyWindow(dummyHwnd);
        return false;
    }

    void** vtbl = *reinterpret_cast<void***>(dummySwap.Get());
    if (!vtbl) {
        DestroyWindow(dummyHwnd);
        return false;
    }

    ComPtr<IDXGISwapChain1> dummySwap1;
    const bool hasSwap1 = SUCCEEDED(dummySwap.As(&dummySwap1));

    MH_STATUS status = MH_CreateHook(vtbl[kVtblIndexPresent], reinterpret_cast<void*>(&HookedPresent), reinterpret_cast<void**>(&g_originalPresent));
    if (status != MH_OK) return false;
    m_createdPresent = true;

    status = MH_CreateHook(vtbl[kVtblIndexResizeBuffers], reinterpret_cast<void*>(&HookedResizeBuffers), reinterpret_cast<void**>(&g_originalResizeBuffers));
    if (status != MH_OK) return false;
    m_createdResizeBuffers = true;

    if (hasSwap1) {
        status = MH_CreateHook(vtbl[kVtblIndexPresent1], reinterpret_cast<void*>(&HookedPresent1), reinterpret_cast<void**>(&g_originalPresent1));
        if (status == MH_OK) {
            m_createdPresent1 = true;
        } else {
            m_present1HookAvailable = false;
        }

        ComPtr<IDXGISwapChain3> dummySwap3;
        if (SUCCEEDED(dummySwap.As(&dummySwap3))) {
            status = MH_CreateHook(vtbl[kVtblIndexResizeBuffers1], reinterpret_cast<void*>(&HookedResizeBuffers1), reinterpret_cast<void**>(&g_originalResizeBuffers1));
            if (status == MH_OK) {
                m_createdResizeBuffers1 = true;
            } else {
                m_resizeBuffers1HookAvailable = false;
            }
        } else {
            m_resizeBuffers1HookAvailable = false;
        }
    } else {
        m_present1HookAvailable = false;
        m_resizeBuffers1HookAvailable = false;
    }

    // Release dummy COM objects before enabling hooks.
    if (dummySwap1) dummySwap1.Reset();
    dummySwap.Reset();
    dummyContext.Reset();
    dummyDevice.Reset();
    DestroyWindow(dummyHwnd);

    if (m_createdResizeBuffers1) {
        status = MH_EnableHook(vtbl[kVtblIndexResizeBuffers1]);
        if (status != MH_OK) m_resizeBuffers1HookAvailable = false;
    }
    if (m_createdPresent1) {
        status = MH_EnableHook(vtbl[kVtblIndexPresent1]);
        if (status != MH_OK) m_present1HookAvailable = false;
    }
    if (m_createdResizeBuffers) {
        status = MH_EnableHook(vtbl[kVtblIndexResizeBuffers]);
        if (status != MH_OK) return false;
    }
    status = MH_EnableHook(vtbl[kVtblIndexPresent]);
    if (status != MH_OK) return false;

    return true;
}

void HookManager::Initialize() {
    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    m_qpcFreq = static_cast<uint64_t>(freq.QuadPart);
    m_pid = GetCurrentProcessId();
    m_lastGoodConfig = OpenWarpMakeDefaultConfig();

    if (!OpenSharedMappings()) {
        DebugLog(L"Shared memory open failed");
        return;
    }
    WriteInitTelemetry(HookInitializing, ErrNone, WarnNone);

    if (!InstallHooks()) {
        WriteErrorTelemetry(HookError, ErrMinHookCreate, WarnNone);
        DebugLog(L"Hook installation failed");
        return;
    }

    const uint32_t warning = !m_present1HookAvailable ? WarnPresent1Unavailable
        : (!m_resizeBuffers1HookAvailable ? WarnResizeBuffersHookMissing : WarnNone);
    WriteInitTelemetry(HookHooked, ErrNone, warning);
    m_hookReady.store(true, std::memory_order_release);
    DebugLog(L"D3D11 hooks active");
}

void HookManager::DisableAllHooks() {
    m_hookReady.store(false, std::memory_order_release);
    if (!m_minHookInitialized.exchange(false, std::memory_order_acq_rel)) return;
    MH_DisableHook(MH_ALL_HOOKS);
    MH_RemoveHook(MH_ALL_HOOKS);
    if (m_ownsMinHook) MH_Uninitialize();
    m_createdPresent = m_createdPresent1 = m_createdResizeBuffers = m_createdResizeBuffers1 = false;
    if (m_telemetry) WriteErrorTelemetry(HookDisabled, ErrNone, WarnNone);
}

// ---------------------------------------------------------------------------
// Input / pipeline helpers
// ---------------------------------------------------------------------------

void HookManager::EnsureInputMap(uint64_t nowQpc) {
    if (m_input) {
        if (OpenWarpInputHelperAlive(m_input, nowQpc)) return;
        // Helper stopped, crashed or is restarting: drop the stale view and reopen later.
        UnmapViewOfFile(m_input);
        m_input = nullptr;
        if (m_inputMap) {
            CloseHandle(m_inputMap);
            m_inputMap = nullptr;
        }
    }
    if (nowQpc < m_lastInputOpenAttemptQpc) return;
    m_lastInputOpenAttemptQpc = nowQpc + m_qpcFreq / 2; // retry twice per second

    HANDLE h = OpenFileMappingW(FILE_MAP_READ, FALSE, OPENWARP_INPUT_MAP_NAME);
    if (!h) return;
    const auto* view = static_cast<const OpenWarpInputBuffer*>(MapViewOfFile(h, FILE_MAP_READ, 0, 0, sizeof(OpenWarpInputBuffer)));
    if (!view) {
        CloseHandle(h);
        return;
    }
    m_inputMap = h;
    m_input = view;
}

DevicePipeline* HookManager::GetOrCreatePipeline(ID3D11Device* device, uint32_t& errorCode) {
    errorCode = ErrNone;
    auto it = m_pipelines.find(device);
    if (it != m_pipelines.end()) {
        if (it->second.valid) return &it->second;
        if (it->second.initError != ErrNone) {
            errorCode = it->second.initError;
            return nullptr;
        }
    } else {
        DevicePipeline fresh{};
        it = m_pipelines.emplace(device, std::move(fresh)).first;
    }
    DevicePipeline& p = it->second;

    ComPtr<ID3DBlob> vsBlob, psBlob;
    std::string err;
    if (!CompileShader("VSMain", "vs_5_0", vsBlob, err) || !CompileShader("PSMain", "ps_5_0", psBlob, err)) {
        std::wstring werr(err.begin(), err.end());
        DebugLog(werr.c_str());
        p.initError = ErrShaderCompile;
        errorCode = p.initError;
        return nullptr;
    }

    HRESULT hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &p.vs);
    if (SUCCEEDED(hr)) hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &p.ps);
    if (FAILED(hr)) { p.initError = ErrPipelineCreate; errorCode = p.initError; return nullptr; }

    D3D11_BUFFER_DESC cbd{};
    cbd.ByteWidth = sizeof(WarpConstants);
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    hr = device->CreateBuffer(&cbd, nullptr, &p.cb);
    if (FAILED(hr)) { p.initError = ErrConstantBufferCreate; errorCode = p.initError; return nullptr; }

    D3D11_SAMPLER_DESC samp{};
    samp.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samp.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samp.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samp.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samp.ComparisonFunc = D3D11_COMPARISON_NEVER;
    samp.MinLOD = 0.0f;
    samp.MaxLOD = D3D11_FLOAT32_MAX;
    hr = device->CreateSamplerState(&samp, &p.sampler);
    if (FAILED(hr)) { p.initError = ErrPipelineCreate; errorCode = p.initError; return nullptr; }

    D3D11_RASTERIZER_DESC rs{};
    rs.FillMode = D3D11_FILL_SOLID;
    rs.CullMode = D3D11_CULL_NONE;
    rs.DepthClipEnable = FALSE;
    rs.ScissorEnable = FALSE;
    rs.MultisampleEnable = FALSE;
    rs.AntialiasedLineEnable = FALSE;
    hr = device->CreateRasterizerState(&rs, &p.raster);
    if (FAILED(hr)) { p.initError = ErrPipelineCreate; errorCode = p.initError; return nullptr; }

    D3D11_DEPTH_STENCIL_DESC dsd{};
    dsd.DepthEnable = FALSE;
    dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsd.DepthFunc = D3D11_COMPARISON_ALWAYS;
    dsd.StencilEnable = FALSE;
    hr = device->CreateDepthStencilState(&dsd, &p.depth);
    if (FAILED(hr)) { p.initError = ErrPipelineCreate; errorCode = p.initError; return nullptr; }

    p.valid = true;
    return &p;
}

// ---------------------------------------------------------------------------
// Warp
// ---------------------------------------------------------------------------

bool HookManager::WarpBackbuffer(SwapChainState& st, ID3D11Device* device, ID3D11DeviceContext* ctx, ID3D11Texture2D* backbuffer,
    const D3D11_TEXTURE2D_DESC& bd, const OpenWarpConfig& cfg, PresentCall& call, DevicePipeline& pipeline) {
    // Cache one DEFAULT copy texture + SRV per swapchain. It never holds a backbuffer reference.
    if (!st.copyTex || st.copyWidth != bd.Width || st.copyHeight != bd.Height || st.copyFormat != bd.Format) {
        st.copySrv.Reset();
        st.copyTex.Reset();
        D3D11_TEXTURE2D_DESC ctd{};
        ctd.Width = bd.Width;
        ctd.Height = bd.Height;
        ctd.MipLevels = 1;
        ctd.ArraySize = 1;
        ctd.Format = bd.Format;
        ctd.SampleDesc.Count = 1;
        ctd.SampleDesc.Quality = 0;
        ctd.Usage = D3D11_USAGE_DEFAULT;
        ctd.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        ctd.CPUAccessFlags = 0;
        ctd.MiscFlags = 0;
        HRESULT hr = device->CreateTexture2D(&ctd, nullptr, &st.copyTex);
        if (FAILED(hr)) { call.errorCode = ErrCopyTextureCreate; return false; }
        hr = device->CreateShaderResourceView(st.copyTex.Get(), nullptr, &st.copySrv);
        if (FAILED(hr)) {
            st.copyTex.Reset();
            call.errorCode = ErrCopySrvCreate;
            return false;
        }
        st.copyWidth = bd.Width;
        st.copyHeight = bd.Height;
        st.copyFormat = bd.Format;
    }

    ComPtr<ID3D11RenderTargetView> rtv;
    HRESULT hr = device->CreateRenderTargetView(backbuffer, nullptr, &rtv);
    if (FAILED(hr) || !rtv) { call.errorCode = ErrBackbufferRtvCreate; return false; }

    SavedD3D11State saved{};
    SaveD3D11State(ctx, saved);

    bool ok = false;
    do {
        if (bd.SampleDesc.Count > 1) {
            ctx->ResolveSubresource(st.copyTex.Get(), 0, backbuffer, 0, bd.Format);
            call.flags |= TeleMsaaResolved;
        } else {
            ctx->CopyResource(st.copyTex.Get(), backbuffer);
        }

        WarpConstants constants{};
        constants.uvShiftX = call.uvShiftX;
        constants.uvShiftY = call.uvShiftY;
        constants.edgeMode = cfg.edgeMode;
        constants.padding = 0;

        D3D11_MAPPED_SUBRESOURCE mapped{};
        hr = ctx->Map(pipeline.cb.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
        if (FAILED(hr)) { call.errorCode = ErrWarpDraw; break; }
        std::memcpy(mapped.pData, &constants, sizeof(constants));
        ctx->Unmap(pipeline.cb.Get(), 0);

        ID3D11Buffer* cb = pipeline.cb.Get();
        ID3D11ShaderResourceView* srv = st.copySrv.Get();
        ID3D11SamplerState* sampler = pipeline.sampler.Get();
        const float blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};

        ctx->IASetInputLayout(nullptr);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(pipeline.vs.Get(), nullptr, 0);
        ctx->HSSetShader(nullptr, nullptr, 0);
        ctx->DSSetShader(nullptr, nullptr, 0);
        ctx->GSSetShader(nullptr, nullptr, 0);
        ctx->PSSetShader(pipeline.ps.Get(), nullptr, 0);
        ctx->VSSetConstantBuffers(0, 1, &cb);
        ctx->PSSetShaderResources(0, 1, &srv);
        ctx->PSSetSamplers(0, 1, &sampler);
        ctx->RSSetState(pipeline.raster.Get());
        ctx->OMSetDepthStencilState(pipeline.depth.Get(), 0);
        ctx->OMSetBlendState(nullptr, blendFactor, 0xFFFFFFFF);
        ID3D11RenderTargetView* rt = rtv.Get();
        ctx->OMSetRenderTargets(1, &rt, nullptr);
        D3D11_VIEWPORT vp{};
        vp.Width = static_cast<float>(bd.Width);
        vp.Height = static_cast<float>(bd.Height);
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        ctx->RSSetViewports(1, &vp);
        ctx->Draw(3, 0);
        ok = true;
    } while (false);

    RestoreD3D11State(ctx, saved);
    return ok;
}

// ---------------------------------------------------------------------------
// Frame hooks
// ---------------------------------------------------------------------------

void HookManager::BeforePresent(IDXGISwapChain* swapChain, PresentCall& call) {
    LARGE_INTEGER qpc{};
    QueryPerformanceCounter(&qpc);
    const uint64_t entryQpc = static_cast<uint64_t>(qpc.QuadPart);
    call.swapChain = swapChain;
    call.entryQpc = entryQpc;

    std::lock_guard<std::mutex> lock(m_mutex);
    SwapChainState& st = m_swapStates[swapChain];

    // Frame timing relative to the previous call.
    if (st.prevPresentEntry != 0 && entryQpc >= st.prevPresentEntry) {
        call.frameTimeMs = static_cast<double>(entryQpc - st.prevPresentEntry) * 1000.0 / static_cast<double>(m_qpcFreq);
    }
    st.prevPresentEntry = entryQpc;

    // Swapchain description for telemetry and window handle.
    DXGI_SWAP_CHAIN_DESC sd{};
    if (SUCCEEDED(swapChain->GetDesc(&sd))) {
        call.width = sd.BufferDesc.Width;
        call.height = sd.BufferDesc.Height;
        call.format = static_cast<uint32_t>(sd.BufferDesc.Format);
        if (!st.hwnd) st.hwnd = sd.OutputWindow;
    }
    if (!st.hwnd) {
        ComPtr<IDXGISwapChain1> sc1;
        if (SUCCEEDED(swapChain->QueryInterface(IID_PPV_ARGS(&sc1)))) {
            sc1->GetHwnd(&st.hwnd);
        }
    }

    // Read config through its seqlock; fall back to the last good snapshot on writer contention.
    OpenWarpConfig cfg{};
    if (OpenWarpReadSeqlock(m_config, &cfg)) {
        m_lastGoodConfig = OpenWarpSanitizeConfig(cfg);
    }
    cfg = m_lastGoodConfig;
    call.frameStartOffsetMs = cfg.frameStartOffsetMs;

    // Focus, cursor and hotkey state.
    const bool focused = IsWindowFocused(st.hwnd);
    CURSORINFO ci{};
    ci.cbSize = sizeof(ci);
    const bool cursorVisible = GetCursorInfo(&ci) != FALSE && (ci.flags & CURSOR_SHOWING) != 0;

    if (cfg.updateCounter != st.lastConfigUpdateCounter) {
        st.lastConfigUpdateCounter = cfg.updateCounter;
        st.runtimeEnabled = (cfg.enabled != 0);
    }
    const bool hotkeyDown = cfg.toggleHotkeyVK >= 1 && cfg.toggleHotkeyVK <= 0xFE && (GetAsyncKeyState(static_cast<int>(cfg.toggleHotkeyVK)) & 0x8000) != 0;
    if (hotkeyDown && !st.hotkeyWasDown && focused) {
        st.runtimeEnabled = !st.runtimeEnabled;
    }
    st.hotkeyWasDown = hotkeyDown;

    const bool masterEnabled = (cfg.enabled != 0);
    const bool runtimeOn = masterEnabled && st.runtimeEnabled;
    const bool autoPausedCursor = runtimeOn && cfg.autoPauseOnCursorVisible != 0 && cursorVisible;
    const bool autoPausedFocus = runtimeOn && cfg.autoPauseOnFocusLost != 0 && !focused;
    const bool warpAllowed = runtimeOn && !autoPausedCursor && !autoPausedFocus;

    if (masterEnabled && st.runtimeEnabled) call.flags |= TeleWarpEnabled;
    if (masterEnabled && !st.runtimeEnabled) call.flags |= TeleRuntimeToggleOff;
    if (autoPausedCursor) call.flags |= TeleAutoPausedCursor;
    if (cursorVisible) call.flags |= TeleCursorVisible;
    if (focused) call.flags |= TeleWindowFocused;

    // Estimate t_frame_start = previous Present return + offset, then read raw input window.
    EnsureInputMap(entryQpc);
    const bool helperAlive = OpenWarpInputHelperAlive(m_input, entryQpc);
    if (helperAlive) call.flags |= TeleInputHelperAlive;
    else call.warningCode = WarnInputHelperMissing;

    uint64_t frameStartQpc = entryQpc;
    if (st.prevPresentReturn != 0) {
        const double offsetTicks = static_cast<double>(cfg.frameStartOffsetMs) * static_cast<double>(m_qpcFreq) / 1000.0;
        const uint64_t estimated = st.prevPresentReturn + static_cast<uint64_t>(std::llround(std::max(0.0, offsetTicks)));
        frameStartQpc = std::min(estimated, entryQpc);
    }
    call.frameStartQpc = frameStartQpc;
    call.presentPreMs = static_cast<double>(entryQpc - frameStartQpc) * 1000.0 / static_cast<double>(m_qpcFreq);

    OpenWarpInputWindow inputWindow{};
    if (m_input) {
        inputWindow = OpenWarpReadInputWindow(m_input, frameStartQpc, entryQpc);
        const uint64_t lastSample = m_input->lastSampleTimestamp;
        call.lastInputTimestamp = lastSample;
        if (lastSample != 0 && entryQpc >= lastSample) {
            call.inputSampleAgeMs = static_cast<float>(static_cast<double>(entryQpc - lastSample) * 1000.0 / static_cast<double>(m_qpcFreq));
        }
        call.lastInputTimestamp = lastSample;
    }
    call.inputWriteCount = inputWindow.writeCountSnapshot;
    call.inputSampleCount = inputWindow.sampleCount;

    const int64_t dxClamped = std::clamp<int64_t>(inputWindow.dx, INT32_MIN, INT32_MAX);
    const int64_t dyClamped = std::clamp<int64_t>(inputWindow.dy, INT32_MIN, INT32_MAX);
    call.rawDx = static_cast<int32_t>(dxClamped);
    call.rawDy = static_cast<int32_t>(dyClamped);

    // Compute desired shift in pixels using UV shift = (delta_counts * scale) / dimension.
    const double rawShiftX = static_cast<double>(inputWindow.dx) * static_cast<double>(cfg.mouseSensitivityScaleX);
    const double rawShiftY = static_cast<double>(inputWindow.dy) * static_cast<double>(cfg.mouseSensitivityScaleY) * (cfg.invertY ? -1.0 : 1.0);
    const double maxX = static_cast<double>(std::max(0, cfg.maxShiftPixelsX));
    const double maxY = static_cast<double>(std::max(0, cfg.maxShiftPixelsY));
    const double shiftXPx = std::clamp(rawShiftX, -maxX, maxX);
    const double shiftYPx = std::clamp(rawShiftY, -maxY, maxY);
    if (std::fabs(rawShiftX) > maxX + 1e-9 || std::fabs(rawShiftY) > maxY + 1e-9) {
        call.flags |= TeleShiftClamped;
    }

    if (IsHdrFormat(sd.BufferDesc.Format)) call.flags |= TeleHdrFormat;

    const bool hasShift = std::fabs(shiftXPx) > 1e-4 || std::fabs(shiftYPx) > 1e-4;
    if (!warpAllowed || !hasShift || call.width == 0 || call.height == 0) {
        // Nothing to do: preserve flags, leave appliedShift at zero.
        return;
    }

    ComPtr<ID3D11Device> device;
    HRESULT hr = swapChain->GetDevice(IID_PPV_ARGS(&device));
    if (FAILED(hr) || !device) { call.errorCode = ErrD3D11DeviceNull; return; }
    ComPtr<ID3D11DeviceContext> context;
    device->GetImmediateContext(&context);
    if (!context) { call.errorCode = ErrD3D11DeviceNull; return; }

    ComPtr<ID3D11Texture2D> backbuffer;
    hr = swapChain->GetBuffer(0, IID_PPV_ARGS(&backbuffer));
    if (FAILED(hr) || !backbuffer) { call.errorCode = ErrBackbufferGet; return; }

    D3D11_TEXTURE2D_DESC bd{};
    backbuffer->GetDesc(&bd);
    call.width = bd.Width;
    call.height = bd.Height;
    call.format = static_cast<uint32_t>(bd.Format);
    if (IsHdrFormat(bd.Format)) call.flags |= TeleHdrFormat;

    UINT formatSupport = 0;
    hr = device->CheckFormatSupport(bd.Format, &formatSupport);
    const bool srvCapable = SUCCEEDED(hr)
        && (formatSupport & D3D11_FORMAT_SUPPORT_TEXTURE2D) != 0
        && (formatSupport & D3D11_FORMAT_SUPPORT_SHADER_SAMPLE) != 0;
    if (!srvCapable) {
        call.warningCode = WarnUnsupportedBackbufferFormat;
        DebugLog(L"Backbuffer format cannot be sampled as SRV; warp skipped");
        return;
    }

    uint32_t pipelineError = ErrNone;
    DevicePipeline* pipeline = GetOrCreatePipeline(device.Get(), pipelineError);
    if (!pipeline) {
        call.errorCode = pipelineError != ErrNone ? pipelineError : ErrPipelineCreate;
        return;
    }

    LARGE_INTEGER warpStart{};
    QueryPerformanceCounter(&warpStart);

    const float uvX = static_cast<float>(shiftXPx / static_cast<double>(bd.Width));
    const float uvY = static_cast<float>(shiftYPx / static_cast<double>(bd.Height));

    call.uvShiftX = uvX;
    call.uvShiftY = uvY;
    const bool ok = WarpBackbuffer(st, device.Get(), context.Get(), backbuffer.Get(), bd, cfg, call, *pipeline);

    LARGE_INTEGER warpEnd{};
    QueryPerformanceCounter(&warpEnd);
    call.warpSubmitMs = static_cast<float>(static_cast<double>(warpEnd.QuadPart - warpStart.QuadPart) * 1000.0 / static_cast<double>(m_qpcFreq));
    if (ok) {
        call.appliedShiftX = static_cast<int32_t>(std::lround(shiftXPx));
        call.appliedShiftY = static_cast<int32_t>(std::lround(shiftYPx));
        call.flags |= TeleWarpApplied;
    } else {
        call.uvShiftX = 0.0f;
        call.uvShiftY = 0.0f;
        call.appliedShiftX = 0;
        call.appliedShiftY = 0;
    }
}

void HookManager::AfterPresent(const PresentCall& call) {
    LARGE_INTEGER qpc{};
    QueryPerformanceCounter(&qpc);
    const uint64_t returnQpc = static_cast<uint64_t>(qpc.QuadPart);

    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_swapStates.find(call.swapChain);
    if (it == m_swapStates.end()) return;
    SwapChainState& st = it->second;

    double presentIntervalMs = 0.0;
    if (st.prevTelemetryReturn != 0 && returnQpc >= st.prevTelemetryReturn) {
        presentIntervalMs = static_cast<double>(returnQpc - st.prevTelemetryReturn) * 1000.0 / static_cast<double>(m_qpcFreq);
    }
    st.prevTelemetryReturn = returnQpc;
    st.prevPresentReturn = returnQpc;

    if (!m_telemetry) return;
    const uint64_t frameId = ++m_frameCounter;
    const uint64_t prevSeq = OpenWarpSeqlockStartWrite(m_telemetry);

    m_telemetry->frameId = frameId;
    m_telemetry->rawMouseDeltaX = call.rawDx;
    m_telemetry->rawMouseDeltaY = call.rawDy;
    m_telemetry->appliedShiftX = call.appliedShiftX;
    m_telemetry->appliedShiftY = call.appliedShiftY;
    m_telemetry->uvShiftX = call.uvShiftX;
    m_telemetry->uvShiftY = call.uvShiftY;
    m_telemetry->frameStartOffsetMs = call.frameStartOffsetMs;
    m_telemetry->frameTimeMs = static_cast<float>(call.frameTimeMs);
    m_telemetry->presentIntervalMs = static_cast<float>(presentIntervalMs);
    m_telemetry->presentPreMs = static_cast<float>(call.presentPreMs);
    m_telemetry->warpSubmitMs = call.warpSubmitMs;
    m_telemetry->inputSampleAgeMs = call.inputSampleAgeMs;
    m_telemetry->inputSampleCount = call.inputSampleCount;
    m_telemetry->flags = call.flags;
    m_telemetry->hookState = HookHooked;
    m_telemetry->apiType = ApiD3D11;
    m_telemetry->currentProcessId = m_pid;
    m_telemetry->backbufferWidth = call.width;
    m_telemetry->backbufferHeight = call.height;
    m_telemetry->backbufferFormat = call.format;
    m_telemetry->lastErrorCode = call.errorCode;
    m_telemetry->lastWarningCode = call.warningCode;
    m_telemetry->inputRingWriteCount = call.inputWriteCount;
    m_telemetry->lastInputTimestamp = call.lastInputTimestamp;

    OpenWarpSeqlockEndWrite(m_telemetry, prevSeq);
}

void HookManager::BeforeResize(IDXGISwapChain* swapChain) {
    // Must release copy resources BEFORE the original ResizeBuffers call.
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_swapStates.find(swapChain);
    if (it != m_swapStates.end()) {
        it->second.copySrv.Reset();
        it->second.copyTex.Reset();
        it->second.copyWidth = 0;
        it->second.copyHeight = 0;
        it->second.copyFormat = DXGI_FORMAT_UNKNOWN;
        it->second.prevPresentEntry = 0;
        it->second.prevPresentReturn = 0;
        it->second.prevTelemetryReturn = 0;
        m_swapStates.erase(it);
    }
}

DWORD WINAPI InitThreadProc(LPVOID) {
    g_manager.Initialize();
    return 0;
}

} // namespace

// ---------------------------------------------------------------------------
// DLL entry point and exports
// ---------------------------------------------------------------------------

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        // Only spawn the worker thread here. No shared-memory, MinHook, COM or lock work in DllMain.
        HANDLE thread = CreateThread(nullptr, 0, InitThreadProc, nullptr, 0, nullptr);
        if (thread) CloseHandle(thread);
    }
    // PROCESS_DETACH deliberately does nothing: no lock-taking cleanup under loader lock.
    return TRUE;
}

extern "C" __declspec(dllexport) bool OpenWarp_IsHooked() noexcept {
    return g_manager.IsHooked();
}

extern "C" __declspec(dllexport) void OpenWarp_ForceUnhook() noexcept {
    g_manager.DisableAllHooks();
}
