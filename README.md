# OpenWarp — Late-Stage Reprojection Tool für Windows

> **Experimentelles 2D-Post-Processing Reprojection System** für Offline-Singleplayer-Spiele.
> Inspiriert von **NVIDIA Reflex 2 Frame Warp** — lokal, kostenlos, Open Source.

## 🎯 Ziel

Unmittelbar vor `Present` / `vkQueuePresentKHR` wird das aktuelle **Maus-Raw-Input-Delta** ausgelesen und das fertig gerenderte Bild per **GPU-Shader** um wenige Pixel verschoben, um die **wahrgenommene Kameradrehungs-Latenz** zu verringern.

## ⚠️ Wichtige Hinweise

- **Nur Offline-Singleplayer-Spiele!** Keine Multiplayer/Anti-Cheat-Spiele.
- **Experimentell** — kann Artefakte erzeugen (HUD wird mitverschoben, Ränder).
- **Windows 10/11 x64 only** — Admin-Rechte für DLL Injection nötig.
- **AMD/NVIDIA/Intel GPUs** mit DX11/Vulkan Support.

## 🏗️ Architektur

```
┌─────────────────────────────────────────────────────────────┐
│                    OpenWarp.UI (VB.NET)                     │
│  • Profil-Verwaltung (JSON)                                 │
│  • Live Telemetrie (Shared Memory)                          │
│  • Spiel starten mit DLL Injection                          │
│  • Dark Theme, DPI-aware WinForms                           │
└─────────────────────┬───────────────────────────────────────┘
                      │ MemoryMappedFile
                      ▼
┌─────────────────────────────────────────────────────────────┐
│              OpenWarp.D3D11.dll (C++20, x64)                │
│  • MinHook: IDXGISwapChain::Present VTable Hook             │
│  • Raw Input Tracker (WM_INPUT + QPC)                       │
│  • HLSL Fullscreen Triangle Warp Shader                     │
│  • Edge Modes: Clamp / Mirror / FadeToBlack                 │
└─────────────────────────────────────────────────────────────┘

Zukünftig:
┌─────────────────────────────────────────────────────────────┐
│           OpenWarp.Vulkan.dll (Vulkan Implicit Layer)       │
│  • vkQueuePresentKHR Hook                                   │
│  • Compute/Graphics Shader Warp                             │
└─────────────────────────────────────────────────────────────┘
```

## 📁 Projektstruktur

```
OpenWarp Late-Warp/
├── OpenWarp.sln                    # VS 2022 Solution
├── src/
│   ├── OpenWarp.Core/              # Shared Header (OpenWarpShared.h)
│   ├── OpenWarp.D3D11/             # D3D11 Hook DLL
│   ├── OpenWarp.Vulkan/            # Vulkan Layer (Stub)
│   └── OpenWarp.UI/                # VB.NET WinForms App
├── temp/                           # NUR HIER Temp-Dateien! (kein %TEMP%)
│   ├── build/                      # Build Output (x64/Debug|Release)
│   ├── logs/                       # Runtime Logs
│   └── shaders/                    # Shader Cache
├── BUILD.md                        # Detaillierte Build-Anleitung
└── README.md
```

## 🚀 Quick Start

### Voraussetzungen
- Visual Studio 2022 mit **C++ Desktop** + **.NET 9 Desktop** Workloads
- Windows 10/11 x64, Admin-Rechte

### Build (Release x64)
```cmd
# Developer Command Prompt for VS 2022 (x64) als Admin öffnen
cd G:\KI Projekte\Local Projekt\OpenWarp Late-Warp
msbuild OpenWarp.sln /p:Configuration=Release /p:Platform=x64 /m
```

### Testen
1. `temp\build\Release\OpenWarp.UI\OpenWarp.UI.exe` starten (Admin)
2. Profil anlegen: Spielname, Exe-Pfad, API=D3D11
3. Sensitivität ~0.1, Max Shift 64px, Edge=Clamp, Hotkey=F8
4. "Profil speichern" → "Spiel starten (Injection)"
5. Im Spiel: **F8** toggelt Warp, Maus bewegen → Bild "nachziehen"

## ⌨️ Konfiguration (pro Profil)

| Parameter | Default | Beschreibung |
|-----------|---------|--------------|
| `MouseSensitivityScaleX/Y` | 0.1 | Pixel-Shift pro Raw-Input-Count |
| `MaxShiftPixelsX/Y` | 64 | Hard-Clamp gegen Artefakte bei Flicks |
| `EdgeMode` | Clamp | `Clamp` \| `Mirror` \| `FadeToBlack` |
| `InvertY` | false | Y-Achse invertieren falls nötig |
| `ToggleHotkey` | F8 | Nur F1-F24 unterstützt |

## 📊 Telemetrie (Live in UI)

- **Raw Delta X/Y** — Roh-Maus-Counts seit letztem Frame
- **Applied Shift X/Y** — Berechneter Pixel-Shift (skaliert + geclamp)
- **Frametime** — ms/Frame (Ziel < 16.67ms @ 60Hz)
- **Warp Time** — GPU-Zeit für Warp-Draw (Ziel < 0.5ms)
- **Hook State** — Unhooked / Hooking / Hooked / HookFailed
- **Frame Counter** — Monoton steigend

## 🔧 Bekannte Limitierungen (Schritt 1)

- **Ganzes Bild wird verschoben** (HUD, UI, Menüs mit)
- **Kein 3D Reprojection** — keine Motion Vectors, kein Depth Buffer Access
- **Rand-Artefakte** — Clamp/Mirror/Fade sind Workarounds
- **Raw Input global** — nicht nur im Spiel-Fokus (Input Sink)
- **Nur D3D11** — Vulkan Layer ist Stub

## 🗺️ Roadmap

- [x] **Schritt 1**: Projekt-Skeleton, Shared Memory, D3D11 Hook, UI, Build-System
- [ ] **Schritt 2**: D3D11 Raw Input + Warp Shader voll funktionsfähig machen
- [ ] **Schritt 3**: Vulkan Implicit Layer implementieren
- [ ] **Schritt 4**: HUD/UI Separation (Heuristik oder Engine-spezifisch)
- [ ] **Schritt 5**: Motion Vector Support für echte 3D Reprojection

## 📜 Lizenz

MIT License — Open Source, kostenlos.
**Nur für Offline-Singleplayer-Spiele.** Keine Anti-Cheat-Bypasses.

## 🤝 Contributing

Issues & PRs welcome. Bitte:
1. Nur Offline-Spiele testen
2. Keine Anti-Cheat-Umgehungen
3. Clean Code, C++20 / VB.NET .NET 9
4. Temp-Dateien **nur** in `temp/`

---

**OpenWarp** — Because latency matters. ⚡