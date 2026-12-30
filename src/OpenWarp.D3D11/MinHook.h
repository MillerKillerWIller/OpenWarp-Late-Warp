#pragma once

// MinHook - Minimal x64 Hook Library (Header-Only Subset)
// Vollständige Version: https://github.com/TsudaKageyu/minhook
// Diese Version enthält nur die für OpenWarp notwendigen Funktionen

#include <windows.h>
#include <cstdint>

namespace MinHook {

// Hook-Status Codes
enum MH_STATUS {
    MH_OK = 0,
    MH_ERROR_ALREADY_INITIALIZED = 1,
    MH_ERROR_NOT_INITIALIZED = 2,
    MH_ERROR_ALREADY_CREATED = 3,
    MH_ERROR_NOT_CREATED = 4,
    MH_ERROR_ENABLED = 5,
    MH_ERROR_DISABLED = 6,
    MH_ERROR_NOT_EXECUTABLE = 7,
    MH_ERROR_UNSUPPORTED_FUNCTION = 8,
    MH_ERROR_MEMORY_ALLOC = 9,
    MH_ERROR_MEMORY_PROTECT = 10,
    MH_ERROR_MODULE_NOT_FOUND = 11,
    MH_ERROR_FUNCTION_NOT_FOUND = 12,
    MH_ERROR_INVALID_PARAMETER = 13
};

// Initialisierung
MH_STATUS MH_Initialize() noexcept;
void MH_Uninitialize() noexcept;

// Hook erstellen
// pTarget: Adresse der Ziel-Funktion
// pDetour: Adresse der Hook-Funktion
// ppOriginal: Ausgabe für Original-Funktions-Pointer (Trampoline)
MH_STATUS MH_CreateHook(void* pTarget, void* pDetour, void** ppOriginal) noexcept;

// Hook entfernen
MH_STATUS MH_RemoveHook(void* pTarget) noexcept;

// Hook aktivieren/deaktivieren
MH_STATUS MH_EnableHook(void* pTarget) noexcept;
MH_STATUS MH_DisableHook(void* pTarget) noexcept;

// Alle Hooks aktivieren/deaktivieren
MH_STATUS MH_EnableAllHooks() noexcept;
MH_STATUS MH_DisableAllHooks() noexcept;

// Status abfragen
MH_STATUS MH_GetHookStatus(void* pTarget, bool* pEnabled) noexcept;

} // namespace MinHook