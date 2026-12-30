# OpenWarp Build-Anleitung

## Voraussetzungen

### Software
- **Visual Studio 2022** (Community/Professional/Enterprise) mit Workload:
  - "Desktop-Entwicklung mit C++" (MSVC v143, Windows 10 SDK 10.0.22621+)
  - ".NET Desktop-Entwicklung" (.NET 9 SDK)
- **CMake 3.25+** (optional, für alternative Builds)
- **Git** (für MinHook Submodul falls gewünscht)

### Hardware
- Windows 10/11 x64
- x64 CPU
- GPU: AMD Radeon (z.B. RX 6650 XT) oder NVIDIA/Intel mit DX11/Vulkan Support

## Verzeichnisstruktur

```
OpenWarp Late-Warp/
├── OpenWarp.sln
├── src/
│   ├── OpenWarp.Core/          # Shared Header (Static Lib)
│   ├── OpenWarp.D3D11/         # D3D11 Hook DLL
│   ├── OpenWarp.Vulkan/        # Vulkan Layer DLL (Stub)
│   └── OpenWarp.UI/            # VB.NET WinForms App
├── temp/                       # AUSSCHLIESSLICHER Temp-Pfad (kein %TEMP%!)
│   ├── build/                  # Build Output (x64/Debug|Release)
│   ├── logs/                   # Runtime Logs
│   └── shaders/                # Shader Cache (falls später genutzt)
└── BUILD.md
```

## Build-Befehle

### 1. Developer Command Prompt öffnen
```cmd
"C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.cmd" -arch=amd64
```
Oder: Windows Start → "Developer Command Prompt for VS 2022" → Als Administrator (für DLL Injection Tests)

### 2. Lösung bauen (MSBuild)
```cmd
cd G:\KI Projekte\Local Projekt\OpenWarp Late-Warp

# Debug Build (x64)
msbuild OpenWarp.sln /p:Configuration=Debug /p:Platform=x64 /m

# Release Build (x64) - EMPFOHLEN für Tests
msbuild OpenWarp.sln /p:Configuration=Release /p:Platform=x64 /m
```

**Output landet in:** `temp\build\Release\OpenWarp.D3D11\OpenWarp.D3D11.dll` etc.

### 3. Nur UI bauen (dotnet)
```cmd
cd G:\KI Projekte\Local Projekt\OpenWarp Late-Warp\src\OpenWarp.UI
dotnet build -c Release -r win-x64 --output ..\..\temp\build\Release\OpenWarp.UI
```

### 4. Nur C++ Projekte bauen
```cmd
# Core (Static Lib)
msbuild src\OpenWarp.Core\OpenWarp.Core.vcxproj /p:Configuration=Release /p:Platform=x64

# D3D11 Hook DLL
msbuild src\OpenWarp.D3D11\OpenWarp.D3D11.vcxproj /p:Configuration=Release /p:Platform=x64

# Vulkan Layer (Stub)
msbuild src\OpenWarp.Vulkan\OpenWarp.Vulkan.vcxproj /p:Configuration=Release /p:Platform=x64
```

## Test-Checkliste

### Vorbereitung
- [ ] Als Administrator ausführen (für DLL Injection & Global\ Memory Mapped Files)
- [ ] Release Build durchführen
- [ ] Offline-Singleplayer-Spiel bereithalten (z.B. ein altes DX11 Spiel ohne Anti-Cheat)

### UI Start
1. `OpenWarp.UI.exe` starten (aus `temp\build\Release\OpenWarp.UI\`)
2. UAC Admin-Bestätigung akzeptieren
3. Dunke Theme UI erscheint

### Profil erstellen
1. **"Hinzufügen"** klicken
2. **Spielname** eingeben (z.B. "TestGame")
3. **Durchsuchen** → Spiel-`.exe` auswählen
4. **API-Typ**: D3D11 lassen
5. **Maus Sens. X/Y**: 0.100 (Default, später kalibrieren)
6. **Max Shift X/Y**: 64 (Default)
7. **Randmodus**: Clamp
8. **Hotkey**: F8 (Klick in Feld → Taste drücken)
9. **Profil speichern** klicken

### Injection Test
1. Profil in Liste auswählen
2. **"Spiel starten (Injection)"** klicken
3. Spiel sollte starten, OpenWarp UI bleibt im Hintergrund
4. Im Spiel: **F8** drücken → Warp toggelt (Telemetrie in UI aktualisiert sich)
5. Maus bewegen → Bild sollte leicht "nachziehen" (Late Warp Effekt)

### Telemetrie prüfen
- **Raw Delta X/Y**: Rohwerte aus Raw Input (sollten bei Mausbewegung ≠ 0 sein)
- **Applied Shift X/Y**: Skalierte & geclampte Pixel (sollten ≤ Max Shift sein)
- **Frametime**: ms pro Frame (Ziel: < 16.67ms für 60fps)
- **Warp Time**: GPU-Zeit für Warp-Draw (Ziel: < 0.5ms)
- **Hook State**: "Hooked" = Erfolg, "HookFailed" = Problem
- **Frame Counter**: Steigert sich pro Frame

### Kalibrierung
1. Im Spiel: Maus ruhig halten → Raw Delta = 0
2. Schnelle 360° Drehung → Max Shift nicht überschreiten
3. `MouseSensitivityScaleX/Y` anpassen bis Shift sich "richtig" anfühlt
4. `MaxShiftPixelsX/Y` begrenzt Artefakte bei Flicks

### Beenden
1. **"Stoppen / Deaktivieren"** klicken → Prozess wird beendet, Config deaktiviert
2. Oder Spiel selbst beenden → UI erkennt Hook State "Unhooked"

## Troubleshooting

| Problem | Lösung |
|---------|--------|
| "Shared Memory Fehler" | UI als Admin starten, Hook DLL im gleichen Bitness (x64) bauen |
| "Injection fehlgeschlagen" | Antivirus prüfen, Spiel als Admin starten, x64/x64 Match prüfen |
| "Hook State: HookFailed" | Spiel nutzt nicht D3D11 Present VTable Index 8 (DXGI SwapChain), Debug-Log prüfen |
| Bild flackert/verschoben | `MaxShiftPixels` reduzieren, `EdgeMode` auf Clamp, Sensitivity runter |
| Kein Raw Input | Spiel nutzt Raw Input nicht (DirectInput/Windows Messages), Test mit anderem Spiel |
| Anti-Cheat Warnung | **Nicht ignorieren!** Nur Offline-Spiele testen |

## Bekannte Einschränkungen (Schritt 1)

1. **Kein 3D Reprojection**: Ganzes Bild (inkl. HUD) wird verschoben
2. **Kein Inpainting**: Schwarze Ränder bei `FadeToBlack` / Spiegelung bei `Mirror`
3. **Nur D3D11**: Vulkan Layer ist Stub
4. **Global Hook**: Raw Input Sink empfängt Input systemweit (nicht nur Spiel-Fokus)
5. **Keine Frame-Pacing Integration**: Einfaches Present-Hook, kein Reflex/Frame-Pacing

## Nächste Schritte (Roadmap)

- **Schritt 2**: Vulkan Layer voll implementieren (`vkQueuePresentKHR` Hook + Compute Shader Warp)
- **Schritt 3**: UI/Depth Separation (HUD nicht warpen) via Heuristik oder Engine-spezifisch
- **Schritt 4**: Motion Vector Support (echte 3D Reprojection)
- **Schritt 5**: NVIDIA Reflex / AMD Anti-Lag Integration für Frame-Pacing

## Lizenz
MIT License - Open Source, kostenlos, nur für Offline-Singleplayer-Spiele.