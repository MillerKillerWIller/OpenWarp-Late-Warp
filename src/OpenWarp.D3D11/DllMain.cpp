// DllMain.cpp - DLL Entry Point für OpenWarp.D3D11

#include "OpenWarpD3D11.h"
#include <windows.h>

namespace OpenWarp::D3D11 {

// Globaler Hook Manager (Singleton)
static HookManager* g_HookManager = nullptr;

} // namespace OpenWarp::D3D11

// -----------------------------------------------------------------------------
// DLL Entry Point
// -----------------------------------------------------------------------------
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    using namespace OpenWarp::D3D11;

    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        // Thread-Attach/Detach Notifications deaktivieren (Performance)
        DisableThreadLibraryCalls(hModule);

        // Hook Manager erstellen und initialisieren
        g_HookManager = new HookManager();
        if (g_HookManager) {
            HRESULT hr = g_HookManager->Initialize(hModule);
            if (FAILED(hr)) {
                delete g_HookManager;
                g_HookManager = nullptr;
                return FALSE;
            }
        }
        break;

    case DLL_PROCESS_DETACH:
        // Sauberes Cleanup
        if (g_HookManager) {
            g_HookManager->Shutdown();
            delete g_HookManager;
            g_HookManager = nullptr;
        }
        HookManager::OnProcessDetach();
        break;
    }
    return TRUE;
}

// -----------------------------------------------------------------------------
// Exportierte Funktionen für manuelle Steuerung (optional)
// -----------------------------------------------------------------------------
extern "C" {

__declspec(dllexport) bool OpenWarp_IsHooked() noexcept {
    using namespace OpenWarp::D3D11;
    return g_HookManager && g_HookManager->IsReady();
}

__declspec(dllexport) void OpenWarp_ForceUnhook() noexcept {
    using namespace OpenWarp::D3D11;
    if (g_HookManager) {
        g_HookManager->Shutdown();
    }
}

} // extern "C"