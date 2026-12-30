#pragma once

// Raw Input Mouse Tracker für hochpräzises Maus-Delta zwischen Frame-Start und Present
// Verwendet WM_INPUT / GetRawInputData mit QueryPerformanceCounter

#include <windows.h>
#include <cstdint>

namespace OpenWarp::D3D11 {

class RawInputTracker {
public:
    RawInputTracker() noexcept = default;
    ~RawInputTracker();

    RawInputTracker(const RawInputTracker&) = delete;
    RawInputTracker& operator=(const RawInputTracker&) = delete;
    RawInputTracker(RawInputTracker&&) = delete;
    RawInputTracker& operator=(RawInputTracker&&) = delete;

    // Initialisierung: Raw Input für Maus registrieren
    // Muss im Kontext des gehakten Prozesses aufgerufen werden
    bool Initialize(HINSTANCE hInstance) noexcept;

    // Cleanup
    void Shutdown() noexcept;

    // Wird bei WM_INPUT aufgerufen (muss vom Hook-Fenster/Message-Pump weitergeleitet werden)
    void OnRawInput(HRAWINPUT hRawInput) noexcept;

    // Frame-Grenzen markieren
    void FrameStart() noexcept;     // Call am Frame-Beginn (z.B. in Present vor Logik)
    void FrameEnd() noexcept;       // Call am Frame-Ende (nach Present)

    // Akkumuliertes Delta seit letztem FrameStart abholen und zurücksetzen
    // Gibt Raw-Counts zurück (NICHT skaliert)
    void GetAndResetDelta(int32_t& outDeltaX, int32_t& outDeltaY) noexcept;

    // Invert Y-Achse (einige Spiele/RAW-Input liefern invertiertes Y)
    void SetInvertY(bool invert) noexcept { m_InvertY = invert; }

    // Prüfen ob Initialisierung erfolgreich war
    bool IsInitialized() const noexcept { return m_Initialized; }

private:
    // Raw Input Verarbeitung
    void ProcessRawInput(const RAWINPUT& raw) noexcept;

    // State
    bool m_Initialized = false;
    bool m_InvertY = false;

    // Akkumulator für aktuellen Frame
    int64_t m_AccumulatedX = 0;
    int64_t m_AccumulatedY = 0;

    // Letzter Frame-Wert (für GetAndResetDelta)
    int32_t m_LastFrameDeltaX = 0;
    int32_t m_LastFrameDeltaY = 0;

    // Registrierung
    bool m_RawInputRegistered = false;
};

} // namespace OpenWarp::D3D11