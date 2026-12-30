// RawInputTracker.cpp - Implementation

#include "RawInputTracker.h"
#include <cassert>
#include <vector>

namespace OpenWarp::D3D11 {

RawInputTracker::~RawInputTracker() {
    Shutdown();
}

bool RawInputTracker::Initialize(HINSTANCE /*hInstance*/) noexcept {
    if (m_Initialized) return true;

    // Raw Input Device für Maus registrieren
    RAWINPUTDEVICE rid{};
    rid.usUsagePage = 0x01;       // Generic Desktop
    rid.usUsage = 0x02;           // Mouse
    rid.dwFlags = RIDEV_INPUTSINK | RIDEV_NOLEGACY; // Input Sink = empfängt Input auch ohne Fokus
    rid.hwndTarget = nullptr;     // nullptr = globales Hook für gesamten Prozess

    if (!RegisterRawInputDevices(&rid, 1, sizeof(rid))) {
        // Fehler: Raw Input Registrierung fehlgeschlagen
        return false;
    }

    m_RawInputRegistered = true;
    m_Initialized = true;
    return true;
}

void RawInputTracker::Shutdown() noexcept {
    if (m_RawInputRegistered) {
        // Raw Input Gerät wieder abmelden
        RAWINPUTDEVICE rid{};
        rid.usUsagePage = 0x01;
        rid.usUsage = 0x02;
        rid.dwFlags = RIDEV_REMOVE;
        rid.hwndTarget = nullptr;
        RegisterRawInputDevices(&rid, 1, sizeof(rid));
        m_RawInputRegistered = false;
    }
    m_Initialized = false;
}

void RawInputTracker::OnRawInput(HRAWINPUT hRawInput) noexcept {
    if (!m_Initialized) return;

    UINT size = 0;
    // Erst Größe abfragen
    if (GetRawInputData(hRawInput, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER)) != 0) {
        return; // Fehler bei Größenabfrage
    }

    // Buffer allokieren (Stack für kleine Structs, Heap für große)
    std::vector<uint8_t> buffer(size);
    RAWINPUT* raw = reinterpret_cast<RAWINPUT*>(buffer.data());

    if (GetRawInputData(hRawInput, RID_INPUT, raw, &size, sizeof(RAWINPUTHEADER)) != size) {
        return; // Fehler beim Lesen
    }

    ProcessRawInput(*raw);
}

void RawInputTracker::ProcessRawInput(const RAWINPUT& raw) noexcept {
    // Nur Maus-Input verarbeiten
    if (raw.header.dwType != RIM_TYPEMOUSE) return;

    const RAWMOUSE& mouse = raw.data.mouse;

    // Relative Bewegung (usFlags & MOUSE_MOVE_RELATIVE)
    // Für Raw Input sind lLastX/lLastY bereits relative Counts
    if (mouse.usFlags & MOUSE_MOVE_RELATIVE) {
        int32_t dx = static_cast<int32_t>(mouse.lLastX);
        int32_t dy = static_cast<int32_t>(mouse.lLastY);

        if (m_InvertY) dy = -dy;

        // Akkumulieren (64-bit um Überlauf bei extremen Werten zu vermeiden)
        m_AccumulatedX += dx;
        m_AccumulatedY += dy;
    }
    // Absolute Koordinaten (MOUSE_MOVE_ABSOLUTE) ignorieren wir für Relative-Mode-Spiele
    // Die meisten FPS-Spiele nutzen Relative Mode
}

void RawInputTracker::FrameStart() noexcept {
    // Am Frame-Start: Akkumulator zurücksetzen
    m_AccumulatedX = 0;
    m_AccumulatedY = 0;
}

void RawInputTracker::FrameEnd() noexcept {
    // Am Frame-Ende: Akkumulierte Werte in LastFrame speichern
    // Clamp auf int32_t Range
    if (m_AccumulatedX > INT32_MAX) m_AccumulatedX = INT32_MAX;
    else if (m_AccumulatedX < INT32_MIN) m_AccumulatedX = INT32_MIN;
    if (m_AccumulatedY > INT32_MAX) m_AccumulatedY = INT32_MAX;
    else if (m_AccumulatedY < INT32_MIN) m_AccumulatedY = INT32_MIN;

    m_LastFrameDeltaX = static_cast<int32_t>(m_AccumulatedX);
    m_LastFrameDeltaY = static_cast<int32_t>(m_AccumulatedY);
}

void RawInputTracker::GetAndResetDelta(int32_t& outDeltaX, int32_t& outDeltaY) noexcept {
    outDeltaX = m_LastFrameDeltaX;
    outDeltaY = m_LastFrameDeltaY;
    // LastFrame wird bei nächstem FrameStart/FrameEnd überschrieben
}

} // namespace OpenWarp::D3D11