// OpenWarpD3D11.cpp - D3D11 Present Hook Implementation

#include "OpenWarpD3D11.h"
#include "RawInputTracker.h"
#include "WarpShader.h"
#include "MinHook.h"
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <cassert>

namespace OpenWarp::D3D11 {

using Microsoft::WRL::ComPtr;

// -----------------------------------------------------------------------------
// Static Members
// -----------------------------------------------------------------------------
HookManager::PresentFn HookManager::s_OriginalPresent = nullptr;

// -----------------------------------------------------------------------------
// HookManager Implementation
// -----------------------------------------------------------------------------
HookManager::~HookManager() {
    Shutdown();
}

HRESULT HookManager::Initialize(HMODULE hModule) noexcept {
    if (m_Initialized) return S_OK;

    m_hModule = hModule;

    // QPC Frequenz ermitteln
    QueryPerformanceFrequency(&m_QpcFrequency);

    // MinHook initialisieren
    MH_STATUS mhStatus = MH_Initialize();
    if (mhStatus != MH_OK) {
        return E_FAIL;
    }

    // Shared Memory öffnen
    HRESULT hr = OpenSharedMemory();
    if (FAILED(hr)) {
        MH_Uninitialize();
        return hr;
    }

    // Raw Input Tracker initialisieren
    m_RawInputTracker = std::make_unique<RawInputTracker>();
    if (!m_RawInputTracker->Initialize(hModule)) {
        CloseSharedMemory();
        MH_Uninitialize();
        return E_FAIL;
    }

    // Initiale Config lesen
    ReadConfig();

    // Hook installieren
    hr = InstallHook();
    if (FAILED(hr)) {
        m_RawInputTracker->Shutdown();
        CloseSharedMemory();
        MH_Uninitialize();
        return hr;
    }

    m_Initialized = true;
    return S_OK;
}

void HookManager::Shutdown() noexcept {
    if (!m_Initialized) return;

    UninstallHook();

    if (m_RawInputTracker) {
        m_RawInputTracker->Shutdown();
        m_RawInputTracker.reset();
    }

    if (m_WarpShader) {
        m_WarpShader->Shutdown();
        m_WarpShader.reset();
    }

    CloseSharedMemory();

    MH_Uninitialize();

    m_Initialized = false;
    m_HookInstalled = false;
}

void HookManager::OnProcessDetach() noexcept {
    // Static cleanup falls nötig
    s_OriginalPresent = nullptr;
}

HookManager& HookManager::Instance() noexcept {
    static HookManager instance;
    return instance;
}

// -----------------------------------------------------------------------------
// Present Hook
// -----------------------------------------------------------------------------
HRESULT STDMETHODCALLTYPE HookManager::HookedPresent(
    IDXGISwapChain* pSwapChain,
    UINT SyncInterval,
    UINT Flags
) {
    // Instance abrufen
    HookManager& instance = Instance();
    if (!instance.m_Initialized || !instance.m_HookInstalled) {
        // Fallback zu Original
        return s_OriginalPresent ? s_OriginalPresent(pSwapChain, SyncInterval, Flags) : E_FAIL;
    }

    // Frame-Start Zeit messen
    LARGE_INTEGER frameStart;
    QueryPerformanceCounter(&frameStart);

    // Raw Input Frame Start
    instance.m_RawInputTracker->FrameStart();

    // Config neu lesen (Hot-Reload)
    instance.ReadConfig();

    // Warp nur wenn aktiviert
    bool doWarp = (instance.m_pConfig && instance.m_pConfig->enabled != 0);

    // Original Present aufrufen ERST (Spiel rendert Frame)
    HRESULT hr = S_OK;
    if (s_OriginalPresent) {
        hr = s_OriginalPresent(pSwapChain, SyncInterval, Flags);
    }

    // Nach Present: Warp anwenden wenn aktiviert
    if (doWarp && SUCCEEDED(hr) && instance.m_pConfig && instance.m_pTelemetry) {
        instance.OnPresent(pSwapChain, SyncInterval, Flags);
    }

    // Raw Input Frame End
    instance.m_RawInputTracker->FrameEnd();

    // Telemetrie schreiben
    instance.WriteTelemetry();

    // Frame Counter inkrementieren
    instance.m_FrameCounter++;
    if (instance.m_pConfig) instance.m_pConfig->frameCounter = instance.m_FrameCounter;
    if (instance.m_pTelemetry) instance.m_pTelemetry->frameCounter = instance.m_FrameCounter;

    // Timing für Telemetrie
    LARGE_INTEGER frameEnd;
    QueryPerformanceCounter(&frameEnd);
    double frameTimeMs = static_cast<double>(frameEnd.QuadPart - frameStart.QuadPart) * 1000.0 / static_cast<double>(instance.m_QpcFrequency.QuadPart);
    if (instance.m_pTelemetry) {
        instance.m_pTelemetry->frameTimeMs = frameTimeMs;
    }

    return hr;
}

void HookManager::OnPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags) noexcept {
    // Device & Context holen
    ComPtr<ID3D11Device> pDevice;
    pSwapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(pDevice.GetAddressOf()));
    if (!pDevice) return;

    ComPtr<ID3D11DeviceContext> pContext;
    pDevice->GetImmediateContext(pContext.GetAddressOf());
    if (!pContext) return;

    // Backbuffer Dimensionen ermitteln
    ComPtr<ID3D11Texture2D> pBackBuffer;
    HRESULT hr = pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(pBackBuffer.GetAddressOf()));
    if (FAILED(hr) || !pBackBuffer) return;

    D3D11_TEXTURE2D_DESC bbDesc{};
    pBackBuffer->GetDesc(&bbDesc);
    uint32_t width = bbDesc.Width;
    uint32_t height = bbDesc.Height;

    // Warp Shader lazy initialisieren
    if (!m_WarpShader) {
        m_WarpShader = std::make_unique<WarpShader>();
        hr = m_WarpShader->Initialize(pDevice.Get());
        if (FAILED(hr)) {
            m_WarpShader.reset();
            return;
        }
    }

    // Source SRV erstellen (vom Backbuffer)
    ComPtr<ID3D11ShaderResourceView> pSrcSRV;
    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = bbDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;
    srvDesc.Texture2D.MostDetailedMip = 0;

    hr = pDevice->CreateShaderResourceView(pBackBuffer.Get(), &srvDesc, pSrcSRV.GetAddressOf());
    if (FAILED(hr) || !pSrcSRV) return;

    // RTV für Backbuffer (bereits gebunden, aber wir holen es für Draw)
    ComPtr<ID3D11RenderTargetView> pRTV;
    hr = pDevice->CreateRenderTargetView(pBackBuffer.Get(), nullptr, pRTV.GetAddressOf());
    if (FAILED(hr) || !pRTV) return;

    // Maus-Delta holen und Shift berechnen
    int32_t rawDeltaX = 0, rawDeltaY = 0;
    m_RawInputTracker->GetAndResetDelta(rawDeltaX, rawDeltaY);

    // Config Werte lesen
    float sensX = m_pConfig ? m_pConfig->mouseSensitivityScaleX : 0.1f;
    float sensY = m_pConfig ? m_pConfig->mouseSensitivityScaleY : 0.1f;
    int32_t maxShiftX = m_pConfig ? m_pConfig->maxShiftPixelsX : 64;
    int32_t maxShiftY = m_pConfig ? m_pConfig->maxShiftPixelsY : 64;
    OpenWarp::EdgeMode edgeMode = m_pConfig ? m_pConfig->edgeMode : OpenWarp::EdgeMode::Clamp;
    bool invertY = m_pConfig ? (m_pConfig->invertY != 0) : false;

    if (invertY) rawDeltaY = -rawDeltaY;

    // Pixel-Shift berechnen (Raw * Sensitivity)
    int32_t shiftX = static_cast<int32_t>(rawDeltaX * sensX);
    int32_t shiftY = static_cast<int32_t>(rawDeltaY * sensY);

    // Clamp
    if (shiftX > maxShiftX) shiftX = maxShiftX;
    else if (shiftX < -maxShiftX) shiftX = -maxShiftX;
    if (shiftY > maxShiftY) shiftY = maxShiftY;
    else if (shiftY < -maxShiftY) shiftY = -maxShiftY;

    // Warp ausführen
    LARGE_INTEGER warpStart, warpEnd;
    QueryPerformanceCounter(&warpStart);

    m_WarpShader->Execute(
        pContext.Get(),
        pSrcSRV.Get(),
        pRTV.Get(),
        shiftX,
        shiftY,
        width,
        height,
        edgeMode
    );

    QueryPerformanceCounter(&warpEnd);
    double warpTimeMs = static_cast<double>(warpEnd.QuadPart - warpStart.QuadPart) * 1000.0 / static_cast<double>(m_QpcFrequency.QuadPart);

    // Telemetrie aktualisieren
    if (m_pTelemetry) {
        m_pTelemetry->rawMouseDeltaX = rawDeltaX;
        m_pTelemetry->rawMouseDeltaY = rawDeltaY;
        m_pTelemetry->appliedShiftX = shiftX;
        m_pTelemetry->appliedShiftY = shiftY;
        m_pTelemetry->warpTimeMs = warpTimeMs;
        m_pTelemetry->hookState = m_pConfig ? m_pConfig->hookState : OpenWarp::HookState::Hooked;
    }
}

// -----------------------------------------------------------------------------
// Hook Installation via Dummy SwapChain VTable
// -----------------------------------------------------------------------------
HRESULT HookManager::InstallHook() noexcept {
    // Dummy Device & SwapChain erstellen um VTable zu bekommen
    ComPtr<ID3D11Device> pDevice;
    ComPtr<IDXGISwapChain> pSwapChain;

    DXGI_SWAP_CHAIN_DESC scDesc{};
    scDesc.BufferCount = 1;
    scDesc.BufferDesc.Width = 100;
    scDesc.BufferDesc.Height = 100;
    scDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scDesc.BufferDesc.RefreshRate.Numerator = 60;
    scDesc.BufferDesc.RefreshRate.Denominator = 1;
    scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scDesc.OutputWindow = GetDesktopWindow(); // Dummy Window
    scDesc.SampleDesc.Count = 1;
    scDesc.SampleDesc.Quality = 0;
    scDesc.Windowed = TRUE;
    scDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    scDesc.Flags = 0;

    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        &featureLevel,
        1,
        D3D11_SDK_VERSION,
        &scDesc,
        pSwapChain.GetAddressOf(),
        pDevice.GetAddressOf(),
        nullptr,
        nullptr
    );

    if (FAILED(hr)) return hr;

    // VTable Hook: Present ist Index 8 in IDXGISwapChain VTable
    void** pVTable = *reinterpret_cast<void***>(pSwapChain.Get());
    void* pPresent = pVTable[8]; // Present

    // MinHook CreateHook
    MH_STATUS mhStatus = MH_CreateHook(pPresent, &HookedPresentTrampoline, reinterpret_cast<void**>(&s_OriginalPresent));
    if (mhStatus != MH_OK) return E_FAIL;

    mhStatus = MH_EnableHook(pPresent);
    if (mhStatus != MH_OK) return E_FAIL;

    m_HookInstalled = true;

    // Config HookState aktualisieren
    if (m_pConfig) {
        m_pConfig->hookState = OpenWarp::HookState::Hooked;
        m_pConfig->currentProcessId = GetCurrentProcessId();
    }

    return S_OK;
}

void HookManager::UninstallHook() noexcept {
    if (!m_HookInstalled) return;

    // Dummy SwapChain für VTable Adresse
    ComPtr<ID3D11Device> pDevice;
    ComPtr<IDXGISwapChain> pSwapChain;

    DXGI_SWAP_CHAIN_DESC scDesc{};
    scDesc.BufferCount = 1;
    scDesc.BufferDesc.Width = 100;
    scDesc.BufferDesc.Height = 100;
    scDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scDesc.BufferDesc.RefreshRate.Numerator = 60;
    scDesc.BufferDesc.RefreshRate.Denominator = 1;
    scDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scDesc.OutputWindow = GetDesktopWindow();
    scDesc.SampleDesc.Count = 1;
    scDesc.SampleDesc.Quality = 0;
    scDesc.Windowed = TRUE;
    scDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        &featureLevel, 1, D3D11_SDK_VERSION,
        &scDesc, pSwapChain.GetAddressOf(), pDevice.GetAddressOf(), nullptr, nullptr
    );

    if (SUCCEEDED(hr)) {
        void** pVTable = *reinterpret_cast<void***>(pSwapChain.Get());
        void* pPresent = pVTable[8];
        MH_DisableHook(pPresent);
        MH_RemoveHook(pPresent);
    }

    m_HookInstalled = false;

    if (m_pConfig) {
        m_pConfig->hookState = OpenWarp::HookState::Unhooked;
    }
}

// -----------------------------------------------------------------------------
// Shared Memory
// -----------------------------------------------------------------------------
HRESULT HookManager::OpenSharedMemory() noexcept {
    // Config (Read-Only für Hook)
    m_hConfigMap = OpenFileMappingW(FILE_MAP_READ, FALSE, OpenWarp::SHARED_CONFIG_NAME);
    if (!m_hConfigMap) return HRESULT_FROM_WIN32(GetLastError());

    m_pConfig = static_cast<OpenWarp::OpenWarpSharedConfig*>(
        MapViewOfFile(m_hConfigMap, FILE_MAP_READ, 0, 0, OpenWarp::SHARED_CONFIG_SIZE)
    );
    if (!m_pConfig) {
        CloseHandle(m_hConfigMap);
        m_hConfigMap = nullptr;
        return E_FAIL;
    }

    // Telemetry (Read-Write für Hook)
    m_hTelemetryMap = OpenFileMappingW(FILE_MAP_WRITE, FALSE, OpenWarp::SHARED_TELEMETRY_NAME);
    if (!m_hTelemetryMap) {
        UnmapViewOfFile(m_pConfig);
        m_pConfig = nullptr;
        CloseHandle(m_hConfigMap);
        m_hConfigMap = nullptr;
        return HRESULT_FROM_WIN32(GetLastError());
    }

    m_pTelemetry = static_cast<OpenWarp::OpenWarpTelemetry*>(
        MapViewOfFile(m_hTelemetryMap, FILE_MAP_WRITE, 0, 0, OpenWarp::SHARED_TELEMETRY_SIZE)
    );
    if (!m_pTelemetry) {
        CloseHandle(m_hTelemetryMap);
        m_hTelemetryMap = nullptr;
        UnmapViewOfFile(m_pConfig);
        m_pConfig = nullptr;
        CloseHandle(m_hConfigMap);
        m_hConfigMap = nullptr;
        return E_FAIL;
    }

    // Magic validieren
    if (m_pConfig->magic != OpenWarp::OPENWARP_MAGIC ||
        m_pTelemetry->magic != OpenWarp::OPENWARP_MAGIC) {
        CloseSharedMemory();
        return E_FAIL;
    }

    return S_OK;
}

void HookManager::CloseSharedMemory() noexcept {
    if (m_pTelemetry) {
        UnmapViewOfFile(m_pTelemetry);
        m_pTelemetry = nullptr;
    }
    if (m_hTelemetryMap) {
        CloseHandle(m_hTelemetryMap);
        m_hTelemetryMap = nullptr;
    }
    if (m_pConfig) {
        UnmapViewOfFile(m_pConfig);
        m_pConfig = nullptr;
    }
    if (m_hConfigMap) {
        CloseHandle(m_hConfigMap);
        m_hConfigMap = nullptr;
    }
}

void HookManager::ReadConfig() noexcept {
    // Config wird direkt via m_pConfig gelesen (Memory Mapped File)
    // Hier könnten wir auf Änderungen reagieren (z.B. Toggle Hotkey)
    if (m_pConfig && m_RawInputTracker) {
        m_RawInputTracker->SetInvertY(m_pConfig->invertY != 0);
    }
}

void HookManager::WriteTelemetry() noexcept {
    // Telemetrie wird direkt via m_pTelemetry geschrieben
    // In OnPresent bereits geschehen
}

// -----------------------------------------------------------------------------
// Trampoline Function (Global für MinHook)
// -----------------------------------------------------------------------------
HRESULT STDMETHODCALLTYPE HookedPresentTrampoline(
    IDXGISwapChain* pSwapChain,
    UINT SyncInterval,
    UINT Flags
) {
    return HookManager::Instance().HookedPresent(pSwapChain, SyncInterval, Flags);
}

// Helper für externen Zugriff
bool HookManager::IsReady() const noexcept {
    return m_Initialized && m_HookInstalled;
}

} // namespace OpenWarp::D3D11