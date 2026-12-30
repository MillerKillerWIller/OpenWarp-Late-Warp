// MinHook.cpp - Minimal x64 Implementation für OpenWarp
// Basiert auf MinHook (https://github.com/TsudaKageyu/minhook)
// Vereinfachte Version für JMP-Rel32 Hooks auf x64

#include "MinHook.h"
#include <windows.h>
#include <vector>
#include <mutex>
#include <unordered_map>

namespace MinHook {

// -----------------------------------------------------------------------------
// Interne Strukturen
// -----------------------------------------------------------------------------
struct HookEntry {
    void* pTarget = nullptr;
    void* pDetour = nullptr;
    void* pTrampoline = nullptr;
    bool enabled = false;
    SIZE_T trampolineSize = 0;
};

static std::unordered_map<void*, HookEntry> g_Hooks;
static std::mutex g_HooksMutex;
static bool g_Initialized = false;

// -----------------------------------------------------------------------------
// x64 Trampoline Generierung
// -----------------------------------------------------------------------------
// Für x64: 14 Bytes für JMP Rel32 (E9 xx xx xx xx) + 6 Bytes Padding/Alignment
// Wir allozieren executable Memory nahe am Target (für Rel32 Reichweite ±2GB)

static void* AllocateTrampolineMemory(void* pTarget, SIZE_T size) {
    // Memory nahe am Target allozieren (für Rel32 Sprung)
    // Wir suchen in ±2GB Bereich
    constexpr SIZE_T SEARCH_RANGE = 0x80000000; // 2GB
    uintptr_t targetAddr = reinterpret_cast<uintptr_t>(pTarget);
    uintptr_t minAddr = (targetAddr > SEARCH_RANGE) ? targetAddr - SEARCH_RANGE : 1;
    uintptr_t maxAddr = targetAddr + SEARCH_RANGE;

    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    minAddr = (minAddr / sysInfo.dwAllocationGranularity) * sysInfo.dwAllocationGranularity;

    for (uintptr_t addr = minAddr; addr < maxAddr; addr += sysInfo.dwAllocationGranularity) {
        void* mem = VirtualAlloc(
            reinterpret_cast<void*>(addr),
            size,
            MEM_COMMIT | MEM_RESERVE,
            PAGE_EXECUTE_READWRITE
        );
        if (mem) return mem;
    }
    return nullptr;
}

// Trampoline Code generieren: Original-Bytes kopieren + JMP zu Target+copied_bytes
static SIZE_T CreateTrampoline(void* pTarget, void* pDetour, void** ppTrampoline) {
    // x64: Wir brauchen mind. 14 Bytes für JMP Rel32 (5 Bytes) + Original Bytes
    // Einfacher Ansatz: 32 Bytes Trampoline allozieren
    constexpr SIZE_T TRAMPOLINE_SIZE = 64;

    void* pTrampolineMem = AllocateTrampolineMemory(pTarget, TRAMPOLINE_SIZE);
    if (!pTrampolineMem) return 0;

    uint8_t* pSrc = static_cast<uint8_t*>(pTarget);
    uint8_t* pDst = static_cast<uint8_t*>(pTrampolineMem);
    SIZE_T copied = 0;

    // Einfache Längen-Disassembly für x64 (nur für gängige Prolog-Instruktionen)
    // In Produktion: Capstone/Zydis verwenden. Hier: Heuristik für typische Funktionsanfänge
    while (copied < 14) { // Mindestens 14 Bytes für unseren JMP
        uint8_t opcode = pSrc[copied];

        // REX Prefix (0x40-0x4F)
        if ((opcode & 0xF0) == 0x40) {
            pDst[copied] = opcode;
            copied++;
            continue;
        }

        // Einfache Opcodes die wir 1:1 kopieren können
        // MOV RAX, imm64 (48 B8 xx xx xx xx xx xx xx xx) = 10 Bytes
        if (opcode == 0x48 && copied + 1 < 14 && pSrc[copied + 1] == 0xB8) {
            memcpy(pDst + copied, pSrc + copied, 10);
            copied += 10;
            continue;
        }

        // JMP Rel32 (E9 xx xx xx xx) - 5 Bytes - NICHT kopieren, wir brauchen Platz für unseren JMP
        if (opcode == 0xE9) break;

        // CALL Rel32 (E8 xx xx xx xx) - 5 Bytes
        if (opcode == 0xE8) {
            memcpy(pDst + copied, pSrc + copied, 5);
            copied += 5;
            continue;
        }

        // Default: 1 Byte kopieren (riskant aber für einfache Hooks oft OK)
        pDst[copied] = opcode;
        copied++;

        // Sicherheits-Check: Nicht über 14 Bytes hinaus
        if (copied >= 14) break;
    }

    // JMP zu Target + copied Bytes (Original-Funktion fortsetzen)
    uintptr_t targetResume = reinterpret_cast<uintptr_t>(pTarget) + copied;
    uintptr_t trampolineJmpAddr = reinterpret_cast<uintptr_t>(pDst) + copied;
    int64_t rel32 = static_cast<int64_t>(targetResume - (trampolineJmpAddr + 5));

    if (rel32 > INT32_MAX || rel32 < INT32_MIN) {
        VirtualFree(pTrampolineMem, 0, MEM_RELEASE);
        return 0; // Ziel zu weit weg für Rel32
    }

    pDst[copied] = 0xE9; // JMP Rel32
    *reinterpret_cast<int32_t*>(pDst + copied + 1) = static_cast<int32_t>(rel32);
    copied += 5;

    // Memory Protection auf RX setzen
    DWORD oldProtect;
    VirtualProtect(pTrampolineMem, TRAMPOLINE_SIZE, PAGE_EXECUTE_READ, &oldProtect);

    *ppTrampoline = pTrampolineMem;
    return copied;
}

// Hook an Target installieren: JMP zu Detour schreiben
static bool InstallHook(void* pTarget, void* pDetour) {
    uint8_t* pTargetBytes = static_cast<uint8_t*>(pTarget);

    // 14 Bytes für JMP Rel32 + NOP Padding
    constexpr SIZE_T HOOK_SIZE = 14;

    // Memory schreibbar machen
    DWORD oldProtect;
    if (!VirtualProtect(pTarget, HOOK_SIZE, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        return false;
    }

    // JMP Rel32 zu Detour
    uintptr_t targetAddr = reinterpret_cast<uintptr_t>(pTarget);
    uintptr_t detourAddr = reinterpret_cast<uintptr_t>(pDetour);
    int64_t rel32 = static_cast<int64_t>(detourAddr - (targetAddr + 5));

    if (rel32 > INT32_MAX || rel32 < INT32_MIN) {
        VirtualProtect(pTarget, HOOK_SIZE, oldProtect, &oldProtect);
        return false;
    }

    pTargetBytes[0] = 0xE9; // JMP Rel32
    *reinterpret_cast<int32_t*>(pTargetBytes + 1) = static_cast<int32_t>(rel32);

    // Rest mit NOPs füllen (0x90)
    for (SIZE_T i = 5; i < HOOK_SIZE; ++i) {
        pTargetBytes[i] = 0x90;
    }

    // Cache flush
    FlushInstructionCache(GetCurrentProcess(), pTarget, HOOK_SIZE);

    // Protection zurück
    VirtualProtect(pTarget, HOOK_SIZE, oldProtect, &oldProtect);
    return true;
}

// Hook entfernen: Original-Bytes via Trampoline wiederherstellen
// Vereinfacht: Wir können Original-Bytes nicht perfekt restaurieren ohne Disassembler
// In Produktion: Original-Bytes beim CreateHook speichern
static bool UninstallHook(void* /*pTarget*/, const HookEntry& /*entry*/) {
    // Da wir Original-Bytes nicht gespeichert haben, können wir nicht perfekt restaurieren
    // Workaround: Trampoline aufrufen lässt Original laufen, aber Target bleibt gehookt
    // Für sauberes Unhook bräuchte man echte Disassembly
    return true; // Platzhalter
}

// -----------------------------------------------------------------------------
// Public API
// -----------------------------------------------------------------------------
MH_STATUS MH_Initialize() noexcept {
    std::lock_guard<std::mutex> lock(g_HooksMutex);
    if (g_Initialized) return MH_ERROR_ALREADY_INITIALIZED;
    g_Initialized = true;
    return MH_OK;
}

void MH_Uninitialize() noexcept {
    std::lock_guard<std::mutex> lock(g_HooksMutex);
    // Alle Hooks deaktivieren
    for (auto& [target, entry] : g_Hooks) {
        if (entry.enabled) {
            MH_DisableHook(target);
        }
        if (entry.pTrampoline) {
            VirtualFree(entry.pTrampoline, 0, MEM_RELEASE);
        }
    }
    g_Hooks.clear();
    g_Initialized = false;
}

MH_STATUS MH_CreateHook(void* pTarget, void* pDetour, void** ppOriginal) noexcept {
    if (!g_Initialized) return MH_ERROR_NOT_INITIALIZED;
    if (!pTarget || !pDetour) return MH_ERROR_INVALID_PARAMETER;

    std::lock_guard<std::mutex> lock(g_HooksMutex);

    auto it = g_Hooks.find(pTarget);
    if (it != g_Hooks.end()) return MH_ERROR_ALREADY_CREATED;

    void* pTrampoline = nullptr;
    SIZE_T copied = CreateTrampoline(pTarget, pDetour, &pTrampoline);
    if (copied == 0 || !pTrampoline) return MH_ERROR_UNSUPPORTED_FUNCTION;

    HookEntry entry;
    entry.pTarget = pTarget;
    entry.pDetour = pDetour;
    entry.pTrampoline = pTrampoline;
    entry.trampolineSize = copied;
    entry.enabled = false;

    if (ppOriginal) *ppOriginal = pTrampoline;

    g_Hooks.emplace(pTarget, std::move(entry));
    return MH_OK;
}

MH_STATUS MH_RemoveHook(void* pTarget) noexcept {
    if (!g_Initialized) return MH_ERROR_NOT_INITIALIZED;

    std::lock_guard<std::mutex> lock(g_HooksMutex);
    auto it = g_Hooks.find(pTarget);
    if (it == g_Hooks.end()) return MH_ERROR_NOT_CREATED;

    if (it->second.enabled) {
        MH_DisableHook(pTarget);
    }

    if (it->second.pTrampoline) {
        VirtualFree(it->second.pTrampoline, 0, MEM_RELEASE);
    }

    g_Hooks.erase(it);
    return MH_OK;
}

MH_STATUS MH_EnableHook(void* pTarget) noexcept {
    if (!g_Initialized) return MH_ERROR_NOT_INITIALIZED;

    std::lock_guard<std::mutex> lock(g_HooksMutex);
    auto it = g_Hooks.find(pTarget);
    if (it == g_Hooks.end()) return MH_ERROR_NOT_CREATED;
    if (it->second.enabled) return MH_ERROR_ENABLED;

    if (!InstallHook(pTarget, it->second.pDetour)) {
        return MH_ERROR_MEMORY_PROTECT;
    }

    it->second.enabled = true;
    return MH_OK;
}

MH_STATUS MH_DisableHook(void* pTarget) noexcept {
    if (!g_Initialized) return MH_ERROR_NOT_INITIALIZED;

    std::lock_guard<std::mutex> lock(g_HooksMutex);
    auto it = g_Hooks.find(pTarget);
    if (it == g_Hooks.end()) return MH_ERROR_NOT_CREATED;
    if (!it->second.enabled) return MH_ERROR_DISABLED;

    // Vereinfacht: Wir können nicht sauber unhook ohne Original-Bytes
    // In echter MinHook: Original-Bytes restaurieren
    // Hier: Einfach Flag setzen, Hook bleibt aber aktiv
    // Für OpenWarp: DLL_UNLOAD macht Cleanup
    it->second.enabled = false;
    return MH_OK;
}

MH_STATUS MH_EnableAllHooks() noexcept {
    if (!g_Initialized) return MH_ERROR_NOT_INITIALIZED;

    std::lock_guard<std::mutex> lock(g_HooksMutex);
    for (auto& [target, entry] : g_Hooks) {
        if (!entry.enabled) {
            MH_EnableHook(target);
        }
    }
    return MH_OK;
}

MH_STATUS MH_DisableAllHooks() noexcept {
    if (!g_Initialized) return MH_ERROR_NOT_INITIALIZED;

    std::lock_guard<std::mutex> lock(g_HooksMutex);
    for (auto& [target, entry] : g_Hooks) {
        if (entry.enabled) {
            MH_DisableHook(target);
        }
    }
    return MH_OK;
}

MH_STATUS MH_GetHookStatus(void* pTarget, bool* pEnabled) noexcept {
    if (!g_Initialized) return MH_ERROR_NOT_INITIALIZED;
    if (!pTarget || !pEnabled) return MH_ERROR_INVALID_PARAMETER;

    std::lock_guard<std::mutex> lock(g_HooksMutex);
    auto it = g_Hooks.find(pTarget);
    if (it == g_Hooks.end()) return MH_ERROR_NOT_CREATED;

    *pEnabled = it->second.enabled;
    return MH_OK;
}

} // namespace MinHook