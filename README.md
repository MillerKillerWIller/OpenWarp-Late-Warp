========
DE
========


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

========
EN
========


OpenWarp Late-Warp is an experimental, free, open-source Windows tool designed for select offline single-player games. It implements the principle of "late-stage reprojection"—inspired by NVIDIA’s Frame Warp/Reflex 2—as a 2D post-processing technique that functions without requiring access to the game engine. Immediately before the final frame output (via `Present1` or `ResizeBuffers`), the tool processes current mouse movement—captured by an external helper process—and uses a GPU shader to shift the rendered frame in the direction opposite to the movement, thereby subjectively reducing perceived camera lag.

Architecture & Core Components: A hybrid design—control, profiles, and calibration are handled via a VB.NET GUI (.NET 10 WinForms), while hooks, shaders, and timing logic are implemented in lightweight C++20 (MSVC x64), ensuring no garbage collection (GC) stutter within the render path.

Externalized Raw Input: A separate helper process (`OpenWarp.InputHelper.exe`) captures input using `RIDEV_INPUTSINK` on a thread with `THREAD_PRIORITY_TIME_CRITICAL` priority, writing QPC-timestamped deltas into a shared-memory ring buffer.

Binary-Safe IPC Channel: Utilizes shared memory protected by a seqlock, featuring natural alignment, a version field, a `FrameId`, and `static_assert` checks for `sizeof` and `offsetof` to ensure data integrity.

D3D11 Render Path: Copies the back buffer (including MSAA resolution and HDR handling) into a `DEFAULT` texture with an SRV (Shader Resource View). It saves and restores the pipeline state, hooks `Present1` and `ResizeBuffers`, and executes a resolution-normalized UV-shift shader—supporting clamp, mirror, and "fade-to-black" modes. Controlled Lifecycle: Initiated via `CREATE_SUSPENDED` + `LoadLibrary` (ensuring no lock-cleanup operations occur within `DllMain`). Includes automatic pausing when the cursor becomes visible or focus is lost, as well as a JSON-Lines-formatted undo/safety log located at `G:\KI Projekte\Local Projekt\OpenWarp Late-Warp\temp\logs`.

Test-First Approach: Verification begins with a custom D3D11 test scene featuring a mouse-controlled camera and an FPS cap; a Vulkan implicit layer (incorporating AMD-compatible barriers and layout transitions) will be implemented in a subsequent phase.

Limitations & Scope: Not a replacement for native frame warping. Lacking depth buffers, motion vectors, and separate UI passes, "Stage 1" shifts the entire image—including the HUD and crosshair—which may result in edge artifacts or disocclusion issues during rapid camera movements.

Not an FPS booster or input-latency reducer: Primarily designed to improve the perceived fluidity of camera rotation, assuming a solid baseline frame rate; it does not enhance simulation performance or reduce latency for shooting/clicking actions.

Strictly for offline single-player use: Includes checks against a blocklist/warning system for anti-cheat modules. For titles such as *GTA V Legacy*, use only in Story Mode with BattlEye disabled and no connection to online services.

Kein FPS-Booster und kein Klick-Beschleuniger: Verbessert primär die wahrgenommene Kameradrehung bei bereits ordentlicher Basis-Framerate, nicht Simulation oder Schuss-/Klicklatenz.

Strikt Offline-Singleplayer: Enthält Blocklist-/Warnprüfungen gegen Anti-Cheat-Module; bei Titeln wie GTA V Legacy nur im Story-Modus mit deaktiviertem BattlEye und ohne Online-Kontakt einsetzen.
