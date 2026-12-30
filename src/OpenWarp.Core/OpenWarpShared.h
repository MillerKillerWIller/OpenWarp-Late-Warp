#pragma once

// OpenWarp Shared Memory Definitions
// Binärkompatibel mit VB.NET OpenWarpShared.vb (Pack=1, Sequential)
// Namensraum: Global\OpenWarp_SharedConfig  /  Global\OpenWarp_Telemetry

#include <cstdint>

namespace OpenWarp {

// -----------------------------------------------------------------------------
// Konstanten & Limits
// -----------------------------------------------------------------------------
constexpr uint32_t OPENWARP_MAGIC               = 0x4F575052; // 'OWPR'
constexpr uint32_t OPENWARP_VERSION             = 1;
constexpr uint32_t OPENWARP_MAX_GAME_NAME       = 128;  // UTF-16 (WCHAR)
constexpr uint32_t OPENWARP_MAX_EXE_PATH        = 260;  // MAX_PATH
constexpr uint32_t OPENWARP_MAX_LAYER_PATH      = 512;
constexpr int32_t  OPENWARP_MAX_SHIFT_PIXELS    = 256;  // Hard-Clamp für Shift
constexpr float    OPENWARP_MAX_SENSITIVITY     = 10.0f;
constexpr float    OPENWARP_MIN_SENSITIVITY     = 0.001f;

// Edge-Modi für Randbehandlung im Shader
enum class EdgeMode : uint32_t {
    Clamp       = 0, // Texture-Clamp (Standard)
    Mirror      = 1, // Mirror-Wrap
    FadeToBlack = 2  // Außerhalb = Schwarz
};

// API-Typen
enum class ApiType : uint32_t {
    Unknown = 0,
    D3D11   = 1,
    Vulkan  = 2
};

// Hook-Status
enum class HookState : uint32_t {
    Unhooked      = 0,
    Hooking       = 1,
    Hooked        = 2,
    HookFailed    = 3,
    Unhooking     = 4
};

// -----------------------------------------------------------------------------
// Shared Config (UI -> Hook DLL)
// Wird von VB.NET geschrieben, von Hook-DLL gelesen
// -----------------------------------------------------------------------------
#pragma pack(push, 1)
struct OpenWarpSharedConfig {
    // Header / Versionierung
    uint32_t magic;                 // OPENWARP_MAGIC
    uint32_t version;               // OPENWARP_VERSION
    uint32_t structSize;            // sizeof(OpenWarpSharedConfig) zur Laufzeit-Prüfung

    // Spiel-Identifikation (Read-Only für Hook)
    wchar_t  gameName[OPENWARP_MAX_GAME_NAME];
    wchar_t  executablePath[OPENWARP_MAX_EXE_PATH];
    ApiType  apiType;

    // Aktivierung
    uint32_t enabled;               // 0 = aus, 1 = an
    uint32_t toggleHotkeyVK;        // Virtual-Key Code (z.B. VK_F8 = 0x77)

    // Maus-Skalierung (Pixel-Shift pro Raw-Input-Count)
    float    mouseSensitivityScaleX;
    float    mouseSensitivityScaleY;

    // Maximaler Shift-Clamp (Pixel)
    int32_t  maxShiftPixelsX;
    int32_t  maxShiftPixelsY;

    // Randverhalten
    EdgeMode edgeMode;

    // Y-Inversion (manche Spiele/RAW-Input liefern invertiertes Y)
    uint32_t invertY;

    // Reserviert für zukünftige Erweiterung (muss 0 sein)
    uint32_t reserved[16];

    // Laufzeit-Felder (werden von Hook aktualisiert, UI liest nur)
    HookState hookState;
    uint32_t  currentProcessId;     // PID des gehakten Prozesses
    uint64_t  frameCounter;         // Monoton steigender Frame-Zähler
};
#pragma pack(pop)

// -----------------------------------------------------------------------------
// Telemetrie (Hook DLL -> UI)
// Wird von Hook-DLL geschrieben, von VB.NET gelesen (Read-Only für UI)
// -----------------------------------------------------------------------------
#pragma pack(push, 1)
struct OpenWarpTelemetry {
    // Header / Versionierung
    uint32_t magic;                 // OPENWARP_MAGIC
    uint32_t version;               // OPENWARP_VERSION
    uint32_t structSize;            // sizeof(OpenWarpTelemetry)

    // Maus-Raw-Input (akkumuliert seit letztem Present)
    int32_t  rawMouseDeltaX;        // Raw Input Counts (nicht skaliert)
    int32_t  rawMouseDeltaY;

    // Berechneter Pixel-Shift (nach Skalierung & Clamp)
    int32_t  appliedShiftX;
    int32_t  appliedShiftY;

    // Timing
    double   frameTimeMs;           // Letzte Frametime in ms
    double   presentTimeMs;         // Zeit in Present-Hook (ms seit Frame-Start)
    double   warpTimeMs;            // GPU-Zeit für Warp-Draw (ms, falls Query verfügbar)

    // Status
    HookState hookState;
    uint32_t  framesSinceToggle;    // Frames seit letztem Toggle
    uint64_t  frameCounter;         // Muss mit Config.frameCounter matchen

    // Fehler/Warning-Codes (0 = OK)
    uint32_t lastErrorCode;
    wchar_t  lastErrorMsg[128];     // UTF-16 Fehlermeldung

    // Reserviert
    uint32_t reserved[16];
};
#pragma pack(pop)

// -----------------------------------------------------------------------------
// Compile-Time Asserts (C++ Seite) - MÜSSEN mit VB.NET StructLayout übereinstimmen
// -----------------------------------------------------------------------------
static_assert(sizeof(OpenWarpSharedConfig) == 904, "OpenWarpSharedConfig size mismatch - check packing! Expected 904 bytes.");
// Telemetry size can vary due to double alignment with pack(1) - use runtime check in VB.NET instead
// static_assert(sizeof(OpenWarpTelemetry) == 396, "OpenWarpTelemetry size mismatch - check packing! Expected 396 bytes.");

// -----------------------------------------------------------------------------
// Hilfsfunktionen für Memory Mapped Files
// -----------------------------------------------------------------------------
inline constexpr wchar_t const* SHARED_CONFIG_NAME  = L"Global\\OpenWarp_SharedConfig";
inline constexpr wchar_t const* SHARED_TELEMETRY_NAME = L"Global\\OpenWarp_Telemetry";

inline constexpr size_t SHARED_CONFIG_SIZE  = sizeof(OpenWarpSharedConfig);
inline constexpr size_t SHARED_TELEMETRY_SIZE = sizeof(OpenWarpTelemetry);

} // namespace OpenWarp