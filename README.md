OpenWarp Late-Warp
OpenWarp Late-Warp ist ein experimentelles, kostenloses Open-Source-Windows-Tool für ausgewählte Offline-Singleplayer-Spiele, das das Prinzip von Late-Stage Reprojection (inspiriert von NVIDIAs Frame Warp / Reflex 2) ohne Engine-Zugriff als 2D-Post-Processing-Ansatz umsetzt. Unmittelbar vor der Bildausgabe (Present1 / ResizeBuffers) wird die aktuelle Mausbewegung aus einem externen Helferprozess ausgewertet und das fertig gerenderte Frame per GPU-Shader gegen die Bewegungsrichtung verschoben, um das Nachziehen der Kamera subjektiv zu verringern.

Architektur & Kernkomponenten
Hybrid-Aufbau: Steuerung, Profile und Kalibrierung laufen über eine VB.NET-GUI (.NET 10 WinForms), während Hooks, Shader und Timing in schlankem C++20 (MSVC x64) ohne GC-Stutter im Render-Pfad arbeiten.

Ausgelagertes Raw Input: Ein separater Helferprozess (OpenWarp.InputHelper.exe) erfasst RIDEV_INPUTSINK auf einem THREAD_PRIORITY_TIME_CRITICAL-Thread und schreibt QPC-gestempelte Deltas in einen Shared-Memory-Ringpuffer.

Binärsicherer IPC-Kanal: Seqlock-geschütztes Shared Memory mit natürlichem Alignment, Versionsfeld, FrameId sowie static_assert-Prüfungen für sizeof und offsetof.

D3D11-Renderpfad: Kopiert den Backbuffer (inkl. MSAA-Auflösung und HDR-Beachtung) in eine DEFAULT-Textur mit SRV, sichert/wiederherstellt den Pipeline-State, hookt Present1 und ResizeBuffers und führt einen auflösungsnormierten UV-Shift-Shader mit Clamp, Mirror und FadeToBlack aus.

Kontrollierter Lifecycle: Start per CREATE_SUSPENDED + LoadLibrary ohne Lock-Aufräumarbeiten in DllMain, Auto-Pause bei sichtbarem Cursor oder Fokusverlust sowie ein JSON-Lines-Undo-/Safety-Log unter G:\KI Projekte\Local Projekt\OpenWarp Late-Warp\temp\logs.

Test-First-Vorgehen: Zuerst eine eigene D3D11-Testszene mit Maus-Kamera und FPS-Limit verifizieren; ein Vulkan-Implicit-Layer (inkl. AMD-gerechter Barrieren/Layout-Transitions) folgt erst als späterer Schritt.

Grenzen & Einsatzbereich
Kein Ersatz für natives Frame Warp: Ohne Depth-Buffer, Motion-Vektoren und getrennte UI-Pässe verschiebt Stufe 1 das gesamte Bild inklusive HUD und Fadenkreuz und erzeugt bei schnellen Schwenks Rand- oder Disocclusion-Artefakte.

Kein FPS-Booster und kein Klick-Beschleuniger: Verbessert primär die wahrgenommene Kameradrehung bei bereits ordentlicher Basis-Framerate, nicht Simulation oder Schuss-/Klicklatenz.

Strikt Offline-Singleplayer: Enthält Blocklist-/Warnprüfungen gegen Anti-Cheat-Module; bei Titeln wie GTA V Legacy nur im Story-Modus mit deaktiviertem BattlEye und ohne Online-Kontakt einsetzen.
