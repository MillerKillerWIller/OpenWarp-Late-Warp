#pragma once

// OpenWarp.D3D11 - D3D11 Present Hook + 2D Warp Shader
// Kompiliert als DLL, wird in Zielprozess injiziert

#include "OpenWarpShared.h"
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>

namespace OpenWarp::D3D11 {

using Microsoft::WRL::ComPtr;

// -----------------------------------------------------------------------------
// Forward Declarations
// -----------------------------------------------------------------------------
class RawInputTracker;
class WarpShader;

// -----------------------------------------------------------------------------
// Hook Manager - Hauptklasse für D3D11 Hook
// -----------------------------------------------------------------------------
class HookManager {
public:
    HookManager() noexcept = default;
    ~HookManager();

    // Nicht kopierbar/bewegbar (Singleton-ähnlich im DLL-Kontext)
    HookManager(const HookManager&) = delete;
    HookManager& operator=(const HookManager&) = delete;
    HookManager(HookManager&&) = delete;
    HookManager& operator=(HookManager&&) = delete;

    // Initialisierung: Hook installieren, Shared Memory öffnen, Raw Input registrieren
    HRESULT Initialize(HMODULE hModule) noexcept;

    // Cleanup: Hook entfernen, Ressourcen freigeben
    void Shutdown() noexcept;

    // Wird von DllMain bei PROCESS_DETACH aufgerufen
    static void OnProcessDetach() noexcept;

    // Zugriff auf Singleton-Instanz
    static HookManager& Instance() noexcept;

private:
    // Present-Hook-Funktion (ersetzt IDXGISwapChain::Present)
    static HRESULT STDMETHODCALLTYPE HookedPresent(
        IDXGISwapChain* pSwapChain,
        UINT SyncInterval,
        UINT Flags
    );

    // Original Present-Funktion
    using PresentFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
    static PresentFn s_OriginalPresent;

    // VTable-Hook-Setup über Dummy-SwapChain
    HRESULT InstallHook() noexcept;
    void UninstallHook() noexcept;

    // Per-Frame Logik im Hook
    void OnPresent(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags) noexcept;

    // Shared Memory Zugriff
    HRESULT OpenSharedMemory() noexcept;
    void CloseSharedMemory() noexcept;
    void ReadConfig() noexcept;
    void WriteTelemetry() noexcept;

    // Raw Input Tracker
    std::unique_ptr<RawInputTracker> m_RawInputTracker;

    // Warp Shader
    std::unique_ptr<WarpShader> m_WarpShader;

    // State
    bool m_Initialized = false;
    bool m_HookInstalled = false;
    HMODULE m_hModule = nullptr;

    // Shared Memory Handles
    HANDLE m_hConfigMap = nullptr;
    HANDLE m_hTelemetryMap = nullptr;
    OpenWarp::OpenWarpSharedConfig* m_pConfig = nullptr;
    OpenWarp::OpenWarpTelemetry* m_pTelemetry = nullptr;

    // Timing
    LARGE_INTEGER m_FrameStartTime{};
    LARGE_INTEGER m_QpcFrequency{};
    uint64_t m_FrameCounter = 0;

    // Device Resources (werden bei Bedarf erstellt)
    ComPtr<ID3D11Device> m_Device;
    ComPtr<ID3D11DeviceContext> m_Context;
    ComPtr<IDXGISwapChain> m_SwapChain;
};

// -----------------------------------------------------------------------------
// Globale Hook-Funktion für MinHook Trampoline
// -----------------------------------------------------------------------------
HRESULT STDMETHODCALLTYPE HookedPresentTrampoline(
    IDXGISwapChain* pSwapChain,
    UINT SyncInterval,
    UINT Flags
);

} // namespace OpenWarp::D3D11