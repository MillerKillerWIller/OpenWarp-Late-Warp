// OpenWarp.TestScene - D3D11 test scene for OpenWarp late-warp validation.
// - Mouse look reads raw samples from the external InputHelper ring buffer (never registers Raw Input itself).
// - Default present path: IDXGISwapChain1::Present1 (flip discard). Optional --present legacy uses Present.
// - --msaa 4 switches to a multisampled bitblt swapchain to exercise hook MSAA resolve.
// - F8 toggles camera look (and, in sync, the hook's runtime warp toggle).
// - F9 shows the cursor while look stays enabled to test hook auto-pause on visible cursor.
// - Window can be resized to exercise the ResizeBuffers hook.

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <shellapi.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "OpenWarpShared.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")

using Microsoft::WRL::ComPtr;
using namespace DirectX;
using namespace OpenWarp;

namespace {

constexpr wchar_t kWindowClass[] = L"OpenWarpTestSceneWindow";
constexpr wchar_t kWindowTitle[] = L"OpenWarp TestScene";
constexpr float kMouseLookRadiansPerCount = 0.0015f;
constexpr float kMoveSpeedUnitsPerSecond = 6.0f;

struct Vertex {
    XMFLOAT3 pos;
    XMFLOAT4 color;
};

struct alignas(16) CameraConstants {
    XMMATRIX viewProj;
};

const char kSceneHlsl[] = R"(
cbuffer CameraCB : register(b0)
{
    row_major float4x4 gViewProj;
};

struct VSIn
{
    float3 pos : POSITION;
    float4 color : COLOR0;
};

struct PSIn
{
    float4 pos : SV_POSITION;
    float4 color : COLOR0;
};

PSIn VSMain(VSIn input)
{
    PSIn output;
    output.pos = mul(float4(input.pos, 1.0f), gViewProj);
    output.color = input.color;
    return output;
}

float4 PSMain(PSIn input) : SV_TARGET
{
    return input.color;
}
)";

void AppendLog(const char* action, const std::string& message) {
    SYSTEMTIME st{};
    GetSystemTime(&st);
    char ts[40]{};
    sprintf_s(ts, "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    wchar_t name[64]{};
    swprintf_s(name, L"testsceen-%04u%02u%02u.jsonl", st.wYear, st.wMonth, st.wDay);
    const std::wstring path = std::wstring(OPENWARP_TEMP_LOG_DIR) + L"\\" + name;

    std::string safe;
    for (char ch : message) {
        if (ch == '"' || ch == '\\') { safe += '\\'; safe += ch; }
        else if (static_cast<unsigned char>(ch) >= 0x20) safe += ch;
        else safe += ' ';
    }
    std::string line = "{\"timestamp\":\"";
    line += ts;
    line += "\",\"source\":\"OpenWarp.TestScene\",\"level\":\"info\",\"action\":\"";
    line += action;
    line += "\",\"message\":\"";
    line += safe;
    line += "\"}\n";
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(h, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
        CloseHandle(h);
    }
}

struct Options {
    int width = 1280;
    int height = 720;
    int fps = 60;
    int msaa = 1;
    int maxFrames = 0;
    bool usePresent1 = true;
};

class TestSceneApp {
public:
    bool Initialize(HINSTANCE hinst, const Options& opts);
    int Run();

private:
    static LRESULT CALLBACK WndProcStatic(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    bool CreateMainWindow(HINSTANCE hinst);
    bool CreateDeviceAndSwapChain();
    bool CreatePipeline();
    bool CreateSizeDependentResources();
    bool BuildSceneGeometry();
    void DestroySceneGeometry();
    bool ApplyPendingResize();
    void PumpMessages();
    void WaitUntil(uint64_t targetQpc);
    void HandleHotkeysAndFocus();
    void UpdateCursorVisibility();
    void ClipCursorToClient();
    void RecenterCursorInClient();
    void UpdateInputAndCamera(uint64_t nowQpc);
    void RenderFrame();
    bool PresentFrame();
    void UpdateTitle(uint64_t nowQpc, double intervalMs, double frameMs);
    void CloseInputMapping();
    void TryOpenInputMapping(uint64_t nowQpc);

    Options m_opts{};
    HINSTANCE m_hinst = nullptr;
    HWND m_hwnd = nullptr;
    int m_width = 0;
    int m_height = 0;
    int m_effectiveMsaa = 1;
    bool m_running = true;

    bool m_pendingResize = false;
    int m_pendingWidth = 0;
    int m_pendingHeight = 0;

    ComPtr<ID3D11Device> m_device;
    ComPtr<ID3D11DeviceContext> m_context;
    ComPtr<IDXGISwapChain1> m_swapChain;
    ComPtr<ID3D11RenderTargetView> m_rtv;
    ComPtr<ID3D11Texture2D> m_depthTex;
    ComPtr<ID3D11DepthStencilView> m_dsv;

    ComPtr<ID3D11VertexShader> m_vs;
    ComPtr<ID3D11PixelShader> m_ps;
    ComPtr<ID3D11InputLayout> m_inputLayout;
    ComPtr<ID3D11Buffer> m_vertexBuffer;
    ComPtr<ID3D11Buffer> m_constantBuffer;
    ComPtr<ID3D11RasterizerState> m_rasterState;
    UINT m_vertexCount = 0;

    uint64_t m_qpcFreq = 1;
    uint64_t m_frameIndex = 0;

    // Input helper mapping (read-only).
    HANDLE m_inputMapping = nullptr;
    const OpenWarpInputBuffer* m_input = nullptr;
    uint64_t m_lastInputQpc = 0;
    uint64_t m_nextInputOpenAttemptQpc = 0;
    int32_t m_lastFrameDx = 0;
    int32_t m_lastFrameDy = 0;
    uint32_t m_lastFrameSamples = 0;
    bool m_inputAlive = false;

    // Camera and controls.
    double m_yaw = 0.0;
    double m_pitch = 0.0;
    XMFLOAT3 m_camPos{0.0f, 2.0f, -2.0f};
    bool m_lookEnabled = true;
    bool m_forceCursorVisible = false;
    bool m_f8WasDown = false;
    bool m_f9WasDown = false;
    bool m_focused = false;
    bool m_cursorHidden = false;
    uint64_t m_prevPresentReturn = 0;
    uint64_t m_prevFrameStart = 0;
    double m_smoothedIntervalMs = 0.0;
    double m_smoothedFrameMs = 0.0;
    uint64_t m_lastTitleUpdateQpc = 0;

    static constexpr int kPaletteSize = 8;
    const XMFLOAT4 m_palette[kPaletteSize] = {
        {0.96f, 0.27f, 0.23f, 1.0f}, {0.98f, 0.62f, 0.16f, 1.0f},
        {0.98f, 0.86f, 0.22f, 1.0f}, {0.32f, 0.78f, 0.38f, 1.0f},
        {0.18f, 0.72f, 0.82f, 1.0f}, {0.28f, 0.46f, 0.94f, 1.0f},
        {0.66f, 0.36f, 0.90f, 1.0f}, {0.92f, 0.36f, 0.66f, 1.0f},
    };
};

bool TestSceneApp::CreateMainWindow(HINSTANCE hinst) {
    m_hinst = hinst;
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProcStatic;
    wc.hInstance = hinst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kWindowClass;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;

    RECT rc{0, 0, m_opts.width, m_opts.height};
    AdjustWindowRectEx(&rc, WS_OVERLAPPEDWINDOW, FALSE, 0);
    m_hwnd = CreateWindowExW(0, kWindowClass, kWindowTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
        nullptr, nullptr, hinst, this);
    if (!m_hwnd) return false;
    m_width = m_opts.width;
    m_height = m_opts.height;
    ShowWindow(m_hwnd, SW_SHOW);
    UpdateWindow(m_hwnd);
    return true;
}

bool TestSceneApp::CreateDeviceAndSwapChain() {
    // Start with flip discard for the default single-sample path; MSAA uses a bitblt swapchain.
    auto tryCreate = [&](int msaa, bool flip) -> HRESULT {
        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferCount = flip ? 2 : 1;
        sd.BufferDesc.Width = static_cast<UINT>(m_width);
        sd.BufferDesc.Height = static_cast<UINT>(m_height);
        sd.BufferDesc.RefreshRate.Numerator = 0;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        sd.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
        sd.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
        sd.SampleDesc.Count = static_cast<UINT>(msaa);
        sd.SampleDesc.Quality = 0;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = m_hwnd;
        sd.Windowed = TRUE;
        sd.SwapEffect = flip ? DXGI_SWAP_EFFECT_FLIP_DISCARD : DXGI_SWAP_EFFECT_DISCARD;
        sd.Flags = 0;

        D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
        D3D_FEATURE_LEVEL got{};
        m_device.Reset();
        m_context.Reset();
        ComPtr<IDXGISwapChain> baseSwap;
        const UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
            levels, 2, D3D11_SDK_VERSION, &sd, &baseSwap, &m_device, &got, &m_context);
        if (SUCCEEDED(hr)) {
            m_swapChain.Reset();
            hr = baseSwap.As(&m_swapChain);
            if (SUCCEEDED(hr)) {
                m_effectiveMsaa = msaa;
                AppendLog("d3d.init", "device+swapchain created msaa=" + std::to_string(msaa) + " swapEffect=" + (flip ? "FLIP_DISCARD" : "DISCARD"));
                return S_OK;
            }
        }
        return hr;
    };

    HRESULT hr = E_FAIL;
    if (m_opts.msaa > 1) {
        hr = tryCreate(m_opts.msaa, false);
        if (FAILED(hr)) hr = tryCreate(1, false);
    } else {
        hr = tryCreate(1, true);
        if (FAILED(hr)) hr = tryCreate(1, false);
    }
    if (FAILED(hr)) {
        AppendLog("d3d.init", "D3D11CreateDeviceAndSwapChain failed hr=0x" + std::to_string(static_cast<unsigned long>(hr)));
        return false;
    }
    return CreateSizeDependentResources() && CreatePipeline() && BuildSceneGeometry();
}

bool TestSceneApp::CreateSizeDependentResources() {
    m_rtv.Reset();
    m_dsv.Reset();
    m_depthTex.Reset();
    if (!m_swapChain || m_width <= 0 || m_height <= 0) return false;

    ComPtr<ID3D11Texture2D> backbuffer;
    HRESULT hr = m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backbuffer));
    if (FAILED(hr)) { AppendLog("d3d.rtv", "GetBuffer failed"); return false; }
    hr = m_device->CreateRenderTargetView(backbuffer.Get(), nullptr, &m_rtv);
    if (FAILED(hr)) { AppendLog("d3d.rtv", "CreateRenderTargetView failed"); return false; }

    D3D11_TEXTURE2D_DESC depthDesc{};
    depthDesc.Width = static_cast<UINT>(m_width);
    depthDesc.Height = static_cast<UINT>(m_height);
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D32_FLOAT;
    depthDesc.SampleDesc.Count = static_cast<UINT>(m_effectiveMsaa);
    depthDesc.SampleDesc.Quality = 0;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    hr = m_device->CreateTexture2D(&depthDesc, nullptr, &m_depthTex);
    if (FAILED(hr)) { AppendLog("d3d.depth", "CreateTexture2D failed"); return false; }
    hr = m_device->CreateDepthStencilView(m_depthTex.Get(), nullptr, &m_dsv);
    if (FAILED(hr)) { AppendLog("d3d.depth", "CreateDepthStencilView failed"); return false; }
    return true;
}

bool TestSceneApp::CreatePipeline() {
    ComPtr<ID3DBlob> vsBlob, psBlob, errorBlob;
    HRESULT hr = D3DCompile(kSceneHlsl, std::strlen(kSceneHlsl), "TestScene.hlsl", nullptr, nullptr, "VSMain", "vs_5_0", D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &vsBlob, &errorBlob);
    if (FAILED(hr)) {
        std::string msg = "VS compile failed";
        if (errorBlob) msg.append(": ").append(static_cast<const char*>(errorBlob->GetBufferPointer()), errorBlob->GetBufferSize());
        AppendLog("shader.compile", msg);
        return false;
    }
    errorBlob.Reset();
    hr = D3DCompile(kSceneHlsl, std::strlen(kSceneHlsl), "TestScene.hlsl", nullptr, nullptr, "PSMain", "ps_5_0", D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &psBlob, &errorBlob);
    if (FAILED(hr)) {
        std::string msg = "PS compile failed";
        if (errorBlob) msg.append(": ").append(static_cast<const char*>(errorBlob->GetBufferPointer()), errorBlob->GetBufferSize());
        AppendLog("shader.compile", msg);
        return false;
    }
    if (FAILED(m_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_vs))) return false;
    if (FAILED(m_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_ps))) return false;

    const D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    if (FAILED(m_device->CreateInputLayout(layout, 2, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &m_inputLayout))) return false;

    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = sizeof(CameraConstants);
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr, &m_constantBuffer))) return false;

    D3D11_RASTERIZER_DESC rs{};
    rs.FillMode = D3D11_FILL_SOLID;
    rs.CullMode = D3D11_CULL_NONE;
    rs.DepthClipEnable = TRUE;
    if (FAILED(m_device->CreateRasterizerState(&rs, &m_rasterState))) return false;
    return true;
}

bool TestSceneApp::BuildSceneGeometry() {
    std::vector<Vertex> verts;
    verts.reserve(4096);
    const XMFLOAT4 darkFloor{0.075f, 0.09f, 0.13f, 1.0f};
    const XMFLOAT4 darkCeil{0.045f, 0.055f, 0.085f, 1.0f};
    const XMFLOAT4 wallLeft{0.16f, 0.10f, 0.075f, 1.0f};
    const XMFLOAT4 wallRight{0.075f, 0.11f, 0.16f, 1.0f};
    const XMFLOAT4 endWall{0.11f, 0.11f, 0.14f, 1.0f};
    const XMFLOAT4 pillarBase{0.56f, 0.58f, 0.64f, 1.0f};
    const XMFLOAT4 barColor{0.26f, 0.27f, 0.32f, 1.0f};

    auto quad = [&](const XMFLOAT3& a, const XMFLOAT3& b, const XMFLOAT3& c, const XMFLOAT3& d, const XMFLOAT4& col) {
        verts.push_back({a, col}); verts.push_back({b, col}); verts.push_back({c, col});
        verts.push_back({a, col}); verts.push_back({c, col}); verts.push_back({d, col});
    };
    auto box = [&](float cx, float cy, float cz, float hx, float hy, float hz, const XMFLOAT4& col) {
        const float x0 = cx - hx, x1 = cx + hx, y0 = cy - hy, y1 = cy + hy, z0 = cz - hz, z1 = cz + hz;
        quad({x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x1, y0, z1}, col); // +X
        quad({x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, {x0, y0, z0}, col); // -X
        quad({x0, y1, z0}, {x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, col); // +Y
        quad({x0, y0, z1}, {x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, col); // -Y
        quad({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, col); // +Z
        quad({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, col); // -Z
    };

    // Corridor shell: floor y=0, ceiling y=5.2, side walls x=+-12, end wall z=92.
    quad({-12, 0, -12}, {12, 0, -12}, {12, 0, 92}, {-12, 0, 92}, darkFloor);
    quad({-12, 5.2f, 92}, {12, 5.2f, 92}, {12, 5.2f, -12}, {-12, 5.2f, -12}, darkCeil);
    quad({-12, 0, 92}, {-12, 5.2f, 92}, {-12, 5.2f, -12}, {-12, 0, -12}, wallLeft);
    quad({12, 0, -12}, {12, 5.2f, -12}, {12, 5.2f, 92}, {12, 0, 92}, wallRight);
    quad({-12, 0, 92}, {12, 0, 92}, {12, 5.2f, 92}, {-12, 5.2f, 92}, endWall);

    // Floor stripes for clear horizontal displacement feedback.
    for (int k = 0; k < 23; ++k) {
        const float z = static_cast<float>(k) * 4.0f;
        const XMFLOAT4& c = m_palette[k % kPaletteSize];
        quad({-10.5f, 0.02f, z}, {10.5f, 0.02f, z}, {10.5f, 0.02f, z + 0.18f}, {-10.5f, 0.02f, z + 0.18f}, c);
    }

    // Pillars on both sides.
    for (int k = 0; k < 18; ++k) {
        const float z = 1.0f + static_cast<float>(k) * 5.0f;
        XMFLOAT4 c = pillarBase;
        c.x = 0.45f + 0.08f * static_cast<float>((k * 3) % 5);
        box(-9.5f, 2.6f, z, 0.45f, 2.6f, 0.45f, c);
        box(9.5f, 2.6f, z, 0.45f, 2.6f, 0.45f, c);
        if (k % 3 == 0) {
            const XMFLOAT4& strip = m_palette[k % kPaletteSize];
            box(-9.5f, 2.3f, z - 0.47f, 0.32f, 0.45f, 0.03f, strip);
            box(9.5f, 2.3f, z - 0.47f, 0.32f, 0.45f, 0.03f, strip);
        }
    }

    // Overhead beams.
    for (int k = 0; k < 12; ++k) {
        const float z = 3.0f + static_cast<float>(k) * 7.5f;
        box(0, 4.95f, z, 11.5f, 0.16f, 0.22f, barColor);
    }

    // Floating colored cubes in the play corridor.
    for (int k = 0; k < 17; ++k) {
        const float z = 3.0f + static_cast<float>(k) * 4.6f;
        const float x = 3.6f * std::sin(static_cast<float>(k) * 1.37f);
        const float y = 2.7f + 1.05f * std::cos(static_cast<float>(k) * 1.91f);
        const float h = 0.36f + 0.12f * static_cast<float>(k % 3);
        box(x, y, z, h, h, h, m_palette[(k * 3 + 1) % kPaletteSize]);
    }

    // Far reference blocks (bright, easy to spot while rotating).
    box(0, 1.2f, 90.5f, 2.2f, 1.2f, 0.4f, m_palette[0]);
    box(-5.5f, 2.6f, 90.5f, 1.4f, 2.6f, 0.4f, m_palette[3]);
    box(5.5f, 2.6f, 90.5f, 1.4f, 2.6f, 0.4f, m_palette[4]);

    m_vertexCount = static_cast<UINT>(verts.size());
    D3D11_BUFFER_DESC vbd{};
    vbd.ByteWidth = static_cast<UINT>(verts.size() * sizeof(Vertex));
    vbd.Usage = D3D11_USAGE_IMMUTABLE;
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA init{verts.data(), 0, 0};
    return SUCCEEDED(m_device->CreateBuffer(&vbd, &init, &m_vertexBuffer));
}

void TestSceneApp::DestroySceneGeometry() {
    m_vertexBuffer.Reset();
    m_vertexCount = 0;
}

bool TestSceneApp::Initialize(HINSTANCE hinst, const Options& opts) {
    m_opts = opts;
    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    m_qpcFreq = static_cast<uint64_t>(freq.QuadPart);

    std::error_code ec;
    std::filesystem::create_directories(OPENWARP_TEMP_DIR, ec);
    std::filesystem::create_directories(OPENWARP_TEMP_LOG_DIR, ec);
    std::filesystem::create_directories(OPENWARP_TEMP_SHADER_DIR, ec);

    if (!CreateMainWindow(hinst)) { AppendLog("window.create", "CreateWindowExW failed"); return false; }
    if (!CreateDeviceAndSwapChain()) return false;

    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    m_lastInputQpc = static_cast<uint64_t>(now.QuadPart);
    TryOpenInputMapping(static_cast<uint64_t>(now.QuadPart));
    AppendLog("scene.start", "TestScene initialized");
    return true;
}

bool TestSceneApp::ApplyPendingResize() {
    if (!m_pendingResize) return true;
    m_pendingResize = false;
    const int w = m_pendingWidth;
    const int h = m_pendingHeight;
    if (w <= 0 || h <= 0) return true;

    m_context->OMSetRenderTargets(0, nullptr, nullptr);
    m_rtv.Reset();
    m_dsv.Reset();
    m_depthTex.Reset();
    const HRESULT hr = m_swapChain->ResizeBuffers(0, static_cast<UINT>(w), static_cast<UINT>(h), DXGI_FORMAT_UNKNOWN, 0);
    if (FAILED(hr)) {
        AppendLog("swapchain.resize", "ResizeBuffers failed hr=0x" + std::to_string(static_cast<unsigned long>(hr)));
        return false;
    }
    m_width = w;
    m_height = h;
    AppendLog("swapchain.resize", "ResizeBuffers to " + std::to_string(w) + "x" + std::to_string(h));
    return CreateSizeDependentResources();
}

void TestSceneApp::PumpMessages() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            m_running = false;
            return;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

void TestSceneApp::WaitUntil(uint64_t targetQpc) {
    for (;;) {
        PumpMessages();
        if (!m_running) return;
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        const uint64_t nowQpc = static_cast<uint64_t>(now.QuadPart);
        if (nowQpc >= targetQpc) return;
        const double remainingMs = static_cast<double>(targetQpc - nowQpc) * 1000.0 / static_cast<double>(m_qpcFreq);
        if (remainingMs > 2.0) {
            Sleep(1);
        } else {
            YieldProcessor();
        }
    }
}

void TestSceneApp::UpdateCursorVisibility() {
    const bool desiredHidden = m_lookEnabled && m_focused && !m_forceCursorVisible;
    if (desiredHidden) {
        if (!m_cursorHidden) {
            const int count = ShowCursor(FALSE);
            SetCursor(nullptr);
            ClipCursorToClient();
            m_cursorHidden = true;
            AppendLog("cursor.visibility", "hidden ShowCursor count=" + std::to_string(count));
        }
        // Re-assert every frame: Windows can display the arrow again when the pointer crosses
        // another window or a desktop edge, which would (correctly) trigger hook auto-pause.
        SetCursor(nullptr);
        RecenterCursorInClient();
    } else if (m_cursorHidden) {
        ClipCursor(nullptr);
        const int count = ShowCursor(TRUE);
        SetCursor(LoadCursorW(nullptr, IDC_ARROW));
        m_cursorHidden = false;
        AppendLog("cursor.visibility", "shown ShowCursor count=" + std::to_string(count));
    }
}

void TestSceneApp::ClipCursorToClient() {
    RECT rc{};
    if (!GetClientRect(m_hwnd, &rc)) return;
    POINT tl{rc.left, rc.top};
    POINT br{rc.right, rc.bottom};
    ClientToScreen(m_hwnd, &tl);
    ClientToScreen(m_hwnd, &br);
    RECT clip{tl.x, tl.y, br.x, br.y};
    ClipCursor(&clip);
}

void TestSceneApp::RecenterCursorInClient() {
    RECT rc{};
    if (!GetClientRect(m_hwnd, &rc)) return;
    POINT center{(rc.left + rc.right) / 2, (rc.top + rc.bottom) / 2};
    ClientToScreen(m_hwnd, &center);
    SetCursorPos(center.x, center.y);
}

void TestSceneApp::HandleHotkeysAndFocus() {
    const HWND fg = GetForegroundWindow();
    const HWND root = GetAncestor(m_hwnd, GA_ROOT);
    m_focused = (fg == m_hwnd) || (root != nullptr && fg == root);

    const bool f8Down = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
    const bool f9Down = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
    const bool escDown = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
    if (m_focused) {
        if (f8Down && !m_f8WasDown) {
            m_lookEnabled = !m_lookEnabled;
            AppendLog("input.hotkey", m_lookEnabled ? "F8: look/warp target ON" : "F8: look/warp target OFF");
        }
        if (f9Down && !m_f9WasDown) {
            m_forceCursorVisible = !m_forceCursorVisible;
            AppendLog("input.hotkey", m_forceCursorVisible ? "F9: cursor forced visible (auto-pause test)" : "F9: cursor auto-hidden");
        }
        if (escDown) {
            PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
        }
    }
    m_f8WasDown = f8Down;
    m_f9WasDown = f9Down;
    UpdateCursorVisibility();
}

void TestSceneApp::CloseInputMapping() {
    if (m_input) { UnmapViewOfFile(m_input); m_input = nullptr; }
    if (m_inputMapping) { CloseHandle(m_inputMapping); m_inputMapping = nullptr; }
}

void TestSceneApp::TryOpenInputMapping(uint64_t nowQpc) {
    if (m_input) return;
    if (nowQpc < m_nextInputOpenAttemptQpc) return;
    m_nextInputOpenAttemptQpc = nowQpc + m_qpcFreq; // retry once per second
    HANDLE h = OpenFileMappingW(FILE_MAP_READ, FALSE, OPENWARP_INPUT_MAP_NAME);
    if (!h) return;
    const auto* view = static_cast<const OpenWarpInputBuffer*>(MapViewOfFile(h, FILE_MAP_READ, 0, 0, sizeof(OpenWarpInputBuffer)));
    if (!view) {
        CloseHandle(h);
        return;
    }
    m_inputMapping = h;
    m_input = view;
}

void TestSceneApp::UpdateInputAndCamera(uint64_t nowQpc) {
    TryOpenInputMapping(nowQpc);
    m_inputAlive = OpenWarpInputHelperAlive(m_input, nowQpc);
    m_lastFrameDx = 0;
    m_lastFrameDy = 0;
    m_lastFrameSamples = 0;

    const uint64_t windowStart = m_lastInputQpc;
    m_lastInputQpc = nowQpc;
    if (m_input) {
        const OpenWarpInputWindow w = OpenWarpReadInputWindow(m_input, windowStart, nowQpc);
        const int64_t clampMin = static_cast<int64_t>(INT32_MIN);
        const int64_t clampMax = static_cast<int64_t>(INT32_MAX);
        m_lastFrameDx = static_cast<int32_t>(std::clamp<int64_t>(w.dx, clampMin, clampMax));
        m_lastFrameDy = static_cast<int32_t>(std::clamp<int64_t>(w.dy, clampMin, clampMax));
        m_lastFrameSamples = w.sampleCount;

        if (m_lookEnabled && m_focused) {
            m_yaw += static_cast<double>(w.dx) * kMouseLookRadiansPerCount;
            m_pitch -= static_cast<double>(w.dy) * kMouseLookRadiansPerCount;
            const double limit = 1.45;
            m_pitch = std::clamp(m_pitch, -limit, limit);
        }
    }

    if (m_focused) {
        float moveForward = 0.0f;
        float moveRight = 0.0f;
        if (GetAsyncKeyState('W') & 0x8000) moveForward += 1.0f;
        if (GetAsyncKeyState('S') & 0x8000) moveForward -= 1.0f;
        if (GetAsyncKeyState('D') & 0x8000) moveRight += 1.0f;
        if (GetAsyncKeyState('A') & 0x8000) moveRight -= 1.0f;

        double dt = 1.0 / 60.0;
        if (m_prevFrameStart != 0 && nowQpc > m_prevFrameStart) {
            dt = static_cast<double>(nowQpc - m_prevFrameStart) / static_cast<double>(m_qpcFreq);
        }
        dt = std::clamp(dt, 0.0, 0.1);
        const float sy = static_cast<float>(std::sin(m_yaw));
        const float cy = static_cast<float>(std::cos(m_yaw));
        const float step = kMoveSpeedUnitsPerSecond * static_cast<float>(dt);
        m_camPos.x += (sy * moveForward + cy * moveRight) * step;
        m_camPos.z += (cy * moveForward - sy * moveRight) * step;
        m_camPos.x = std::clamp(m_camPos.x, -8.0f, 8.0f);
        m_camPos.z = std::clamp(m_camPos.z, -8.0f, 82.0f);
        m_camPos.y = 2.0f;
    }
}

void TestSceneApp::RenderFrame() {
    if (!m_rtv || !m_dsv) return;
    const float clearColor[4] = {0.015f, 0.02f, 0.035f, 1.0f};
    m_context->ClearRenderTargetView(m_rtv.Get(), clearColor);
    m_context->ClearDepthStencilView(m_dsv.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
    m_context->OMSetRenderTargets(1, m_rtv.GetAddressOf(), m_dsv.Get());

    D3D11_VIEWPORT vp{};
    vp.TopLeftX = 0.0f;
    vp.TopLeftY = 0.0f;
    vp.Width = static_cast<float>(m_width);
    vp.Height = static_cast<float>(m_height);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    m_context->RSSetViewports(1, &vp);

    const float cp = static_cast<float>(std::cos(m_pitch));
    const XMVECTOR eye = XMLoadFloat3(&m_camPos);
    const XMVECTOR forward = XMVectorSet(static_cast<float>(std::sin(m_yaw)) * cp, static_cast<float>(std::sin(m_pitch)), static_cast<float>(std::cos(m_yaw)) * cp, 0.0f);
    const XMMATRIX view = XMMatrixLookAtLH(eye, XMVectorAdd(eye, forward), XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    const float aspect = static_cast<float>(m_width) / static_cast<float>(std::max(1, m_height));
    const XMMATRIX proj = XMMatrixPerspectiveFovLH(XMConvertToRadians(75.0f), aspect, 0.1f, 220.0f);
    CameraConstants cb{};
    cb.viewProj = XMMatrixMultiply(view, proj);

    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (SUCCEEDED(m_context->Map(m_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        std::memcpy(mapped.pData, &cb, sizeof(cb));
        m_context->Unmap(m_constantBuffer.Get(), 0);
    }

    const UINT stride = sizeof(Vertex);
    const UINT offset = 0;
    ID3D11Buffer* vb = m_vertexBuffer.Get();
    ID3D11Buffer* cbuf = m_constantBuffer.Get();
    m_context->IASetInputLayout(m_inputLayout.Get());
    m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
    m_context->VSSetShader(m_vs.Get(), nullptr, 0);
    m_context->VSSetConstantBuffers(0, 1, &cbuf);
    m_context->PSSetShader(m_ps.Get(), nullptr, 0);
    m_context->RSSetState(m_rasterState.Get());
    m_context->OMSetDepthStencilState(nullptr, 0);
    m_context->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFF);
    m_context->Draw(m_vertexCount, 0);
}

bool TestSceneApp::PresentFrame() {
    HRESULT hr = E_FAIL;
    if (m_opts.usePresent1) {
        DXGI_PRESENT_PARAMETERS params{};
        hr = m_swapChain->Present1(0, 0, &params);
    } else {
        hr = m_swapChain->Present(0, 0);
    }
    if (FAILED(hr)) {
        AppendLog("present.failed", std::string(m_opts.usePresent1 ? "Present1" : "Present") + " hr=0x" + std::to_string(static_cast<unsigned long>(hr)));
        return false;
    }
    return true;
}

void TestSceneApp::UpdateTitle(uint64_t nowQpc, double intervalMs, double frameMs) {
    wchar_t title[512]{};
    swprintf_s(title,
        L"OpenWarp TestScene | FPS %.1f | Interval %.2f ms | Frame %.2f ms | Mouse dx %+d dy %+d (%u Samples) | Look: %s (F8) | Cursor: %s (F9) | %s | MSAA %ux | InputHelper: %s",
        intervalMs > 0.0 ? 1000.0 / intervalMs : 0.0,
        intervalMs, frameMs,
        m_lastFrameDx, m_lastFrameDy, m_lastFrameSamples,
        m_lookEnabled ? L"ON" : L"OFF",
        (m_lookEnabled && m_focused && !m_forceCursorVisible) ? L"HIDDEN" : L"SHOWN",
        m_opts.usePresent1 ? L"Present1" : L"Present",
        static_cast<unsigned>(m_effectiveMsaa),
        m_inputAlive ? L"OK" : L"MISSING");
    SetWindowTextW(m_hwnd, title);
    (void)nowQpc;
}

int TestSceneApp::Run() {
    AppendLog("scene.run", "entering main loop");
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    uint64_t nowQpc = static_cast<uint64_t>(now.QuadPart);
    uint64_t nextFrameQpc = nowQpc;
    uint64_t prevPresentReturn = 0;
    uint64_t prevFrameStart = 0;

    while (m_running) {
        if (m_opts.maxFrames > 0 && m_frameIndex >= static_cast<uint64_t>(m_opts.maxFrames)) break;

        WaitUntil(nextFrameQpc);
        if (!m_running) break;

        QueryPerformanceCounter(&now);
        nowQpc = static_cast<uint64_t>(now.QuadPart);
        m_prevFrameStart = prevFrameStart;
        HandleHotkeysAndFocus();
        if (!m_running) break;

        if (!ApplyPendingResize()) break;
        UpdateInputAndCamera(nowQpc);
        RenderFrame();

        if (!PresentFrame()) {
            m_running = false;
            break;
        }
        QueryPerformanceCounter(&now);
        const uint64_t presentReturn = static_cast<uint64_t>(now.QuadPart);

        const double intervalMs = prevPresentReturn ? static_cast<double>(presentReturn - prevPresentReturn) * 1000.0 / static_cast<double>(m_qpcFreq) : 0.0;
        const double frameMs = prevFrameStart ? static_cast<double>(nowQpc - prevFrameStart) * 1000.0 / static_cast<double>(m_qpcFreq) : 0.0;
        if (intervalMs > 0.0) {
            m_smoothedIntervalMs = (m_smoothedIntervalMs <= 0.0) ? intervalMs : (m_smoothedIntervalMs * 0.9 + intervalMs * 0.1);
        }
        if (frameMs > 0.0) {
            m_smoothedFrameMs = (m_smoothedFrameMs <= 0.0) ? frameMs : (m_smoothedFrameMs * 0.9 + frameMs * 0.1);
        }
        if (m_frameIndex == 0 || (presentReturn - m_lastTitleUpdateQpc) * 1000 >= m_qpcFreq * 100) {
            UpdateTitle(presentReturn, m_smoothedIntervalMs > 0.0 ? m_smoothedIntervalMs : intervalMs, m_smoothedFrameMs > 0.0 ? m_smoothedFrameMs : frameMs);
            m_lastTitleUpdateQpc = presentReturn;
        }

        prevPresentReturn = presentReturn;
        prevFrameStart = nowQpc;
        m_prevPresentReturn = presentReturn;
        m_frameIndex++;

        if (m_opts.fps > 0) {
            const uint64_t period = m_qpcFreq / static_cast<uint64_t>(m_opts.fps);
            const uint64_t target = nowQpc + period;
            nextFrameQpc = (target > presentReturn) ? target : presentReturn;
        } else {
            nextFrameQpc = presentReturn;
        }
    }

    AppendLog("scene.exit", "frames=" + std::to_string(m_frameIndex));
    return 0;
}

LRESULT CALLBACK TestSceneApp::WndProcStatic(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return TRUE;
    }
    auto* app = reinterpret_cast<TestSceneApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!app) return DefWindowProcW(hwnd, msg, wParam, lParam);
    return app->WndProc(hwnd, msg, wParam, lParam);
}

LRESULT TestSceneApp::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED) {
            const int w = LOWORD(lParam);
            const int h = HIWORD(lParam);
            if (w > 0 && h > 0 && m_swapChain) {
                m_pendingWidth = w;
                m_pendingHeight = h;
                m_pendingResize = true;
            }
        }
        return 0;
    case WM_SETCURSOR:
        if (m_cursorHidden || (m_lookEnabled && m_focused && !m_forceCursorVisible)) {
            SetCursor(nullptr);
            return TRUE;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        ClipCursor(nullptr);
        m_running = false;
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

Options ParseArgs(int argc, wchar_t** argv) {
    Options o{};
    for (int i = 1; i < argc; ++i) {
        const std::wstring arg = argv[i];
        auto nextInt = [&](int fallback) -> int {
            if (i + 1 >= argc) return fallback;
            return _wtoi(argv[++i]);
        };
        if (arg == L"--fps") o.fps = std::max(0, nextInt(o.fps));
        else if (arg == L"--msaa") {
            const int m = nextInt(1);
            if (m >= 1 && (m == 1 || m == 2 || m == 4 || m == 8)) o.msaa = m;
        } else if (arg == L"--frames") o.maxFrames = std::max(0, nextInt(0));
        else if (arg == L"--width") o.width = std::clamp(nextInt(1280), 320, 3840);
        else if (arg == L"--height") o.height = std::clamp(nextInt(720), 240, 2160);
        else if (arg == L"--present") {
            if (i + 1 < argc) {
                const std::wstring mode = argv[++i];
                o.usePresent1 = (mode != L"legacy" && mode != L"present");
            }
        }
    }
    return o;
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    std::error_code ec;
    std::filesystem::create_directories(OPENWARP_TEMP_DIR, ec);
    std::filesystem::create_directories(OPENWARP_TEMP_LOG_DIR, ec);
    std::filesystem::create_directories(OPENWARP_TEMP_SHADER_DIR, ec);

    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    Options opts = ParseArgs(argc, argv);
    if (argv) LocalFree(argv);

    TestSceneApp app;
    if (!app.Initialize(hInstance, opts)) {
        MessageBoxW(nullptr, L"OpenWarp.TestScene konnte nicht initialisiert werden. Details: temp\\logs\\testsceen-*.jsonl", L"OpenWarp TestScene", MB_ICONERROR | MB_OK);
        return 1;
    }
    return app.Run();
}
