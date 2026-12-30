' OpenWarp Shared Memory Interop Structures
' Binärkompatibel mit C++ OpenWarpShared.h (Pack=1, Sequential)
' WICHT: Feldreihenfolge, Typgrößen und Pack=1 exakt einhalten!

Imports System.Runtime.InteropServices

Namespace OpenWarp.Interop

    ''' <summary>
    ''' Edge-Modi für Randbehandlung im Shader (entspricht C++ EdgeMode enum)
    ''' </summary>
    Public Enum EdgeMode As UInteger
        Clamp = 0
        Mirror = 1
        FadeToBlack = 2
    End Enum

    ''' <summary>
    ''' API-Typen (entspricht C++ ApiType enum)
    ''' </summary>
    Public Enum ApiType As UInteger
        Unknown = 0
        D3D11 = 1
        Vulkan = 2
    End Enum

    ''' <summary>
    ''' Hook-Status (entspricht C++ HookState enum)
    ''' </summary>
    Public Enum HookState As UInteger
        Unhooked = 0
        Hooking = 1
        Hooked = 2
        HookFailed = 3
        Unhooking = 4
    End Enum

    ''' <summary>
    ''' Shared Config: UI -> Hook DLL (Global\OpenWarp_SharedConfig)
    ''' Größe: 904 Bytes (muss mit C++ static_assert übereinstimmen)
    ''' </summary>
    <StructLayout(LayoutKind.Sequential, Pack:=1, CharSet:=CharSet.Unicode)>
    Public Structure OpenWarpSharedConfig
        ' Header / Versionierung
        Public Magic As UInteger                    ' 4  - OPENWARP_MAGIC (0x4F575052)
        Public Version As UInteger                  ' 4  - OPENWARP_VERSION (1)
        Public StructSize As UInteger               ' 4  - sizeof(OpenWarpSharedConfig) = 904

        ' Spiel-Identifikation (Read-Only für Hook)
        <MarshalAs(UnmanagedType.ByValTStr, SizeConst:=128)>
        Public GameName As String                   ' 256 Bytes (128 WCHAR)

        <MarshalAs(UnmanagedType.ByValTStr, SizeConst:=260)>
        Public ExecutablePath As String             ' 520 Bytes (260 WCHAR)

        Public ApiType As ApiType                   ' 4

        ' Aktivierung
        Public Enabled As UInteger                  ' 4  (0 = aus, 1 = an)
        Public ToggleHotkeyVK As UInteger           ' 4  (Virtual-Key Code, z.B. VK_F8 = &H77)

        ' Maus-Skalierung (Pixel-Shift pro Raw-Input-Count)
        Public MouseSensitivityScaleX As Single     ' 4
        Public MouseSensitivityScaleY As Single     ' 4

        ' Maximaler Shift-Clamp (Pixel)
        Public MaxShiftPixelsX As Integer           ' 4
        Public MaxShiftPixelsY As Integer           ' 4

        ' Randverhalten
        Public EdgeMode As EdgeMode                 ' 4

        ' Y-Inversion
        Public InvertY As UInteger                  ' 4  (0 = nein, 1 = ja)

        ' Reserviert für zukünftige Erweiterung (muss 0 sein)
        <MarshalAs(UnmanagedType.ByValArray, SizeConst:=16)>
        Public Reserved As UInteger()               ' 64 Bytes (16 * 4)

        ' Laufzeit-Felder (werden von Hook aktualisiert, UI liest nur)
        Public HookState As HookState               ' 4
        Public CurrentProcessId As UInteger         ' 4
        Public FrameCounter As ULong                ' 8

        ''' <summary>
        ''' Erstellt eine neue Instanz mit Defaults und korrekter StructSize
        ''' </summary>
        Public Shared Function CreateDefault() As OpenWarpSharedConfig
            Dim cfg As New OpenWarpSharedConfig With {
                .Magic = &H4F575052UI,              ' "OWPR"
                .Version = 1UI,
                .StructSize = 904UI,
                .ApiType = ApiType.D3D11,
                .Enabled = 0UI,
                .ToggleHotkeyVK = &H77UI,           ' VK_F8
                .MouseSensitivityScaleX = 0.1F,
                .MouseSensitivityScaleY = 0.1F,
                .MaxShiftPixelsX = 64,
                .MaxShiftPixelsY = 64,
                .EdgeMode = EdgeMode.Clamp,
                .InvertY = 0UI,
                .Reserved = New UInteger(15) {},
                .HookState = HookState.Unhooked,
                .CurrentProcessId = 0UI,
                .FrameCounter = 0UL
            }
            Return cfg
        End Function

        ''' <summary>
        ''' Gibt die Byte-Größe der Struktur zurück (für MemoryMappedFile)
        ''' </summary>
        Public Shared ReadOnly Property SizeInBytes As Integer
            Get
                Return 904
            End Get
        End Property

        ''' <summary>
        ''' Validiert Magic und StructSize
        ''' </summary>
        Public Function IsValid() As Boolean
            Return Magic = &H4F575052UI AndAlso StructSize = 904UI AndAlso Version = 1UI
        End Function
    End Structure

    ''' <summary>
    ''' Telemetrie: Hook DLL -> UI (Global\OpenWarp_Telemetry)
    ''' Größe: 396 Bytes (muss mit C++ static_assert übereinstimmen)
    ''' </summary>
    <StructLayout(LayoutKind.Sequential, Pack:=1, CharSet:=CharSet.Unicode)>
    Public Structure OpenWarpTelemetry
        ' Header / Versionierung
        Public Magic As UInteger                    ' 4
        Public Version As UInteger                  ' 4
        Public StructSize As UInteger               ' 4

        ' Maus-Raw-Input (akkumuliert seit letztem Present)
        Public RawMouseDeltaX As Integer            ' 4
        Public RawMouseDeltaY As Integer            ' 4

        ' Berechneter Pixel-Shift (nach Skalierung & Clamp)
        Public AppliedShiftX As Integer             ' 4
        Public AppliedShiftY As Integer             ' 4

        ' Timing
        Public FrameTimeMs As Double                ' 8
        Public PresentTimeMs As Double              ' 8
        Public WarpTimeMs As Double                 ' 8

        ' Status
        Public HookState As HookState               ' 4
        Public FramesSinceToggle As UInteger        ' 4
        Public FrameCounter As ULong                ' 8

        ' Fehler/Warning-Codes (0 = OK)
        Public LastErrorCode As UInteger            ' 4
        <MarshalAs(UnmanagedType.ByValTStr, SizeConst:=128)>
        Public LastErrorMsg As String               ' 256 Bytes (128 WCHAR)

        ' Reserviert
        <MarshalAs(UnmanagedType.ByValArray, SizeConst:=16)>
        Public Reserved As UInteger()               ' 64 Bytes (16 * 4)

        ''' <summary>
        ''' Gibt die Byte-Größe der Struktur zurück
        ''' </summary>
        Public Shared ReadOnly Property SizeInBytes As Integer
            Get
                Return 396
            End Get
        End Property

        ''' <summary>
        ''' Validiert Magic und StructSize
        ''' </summary>
        Public Function IsValid() As Boolean
            Return Magic = &H4F575052UI AndAlso StructSize = 396UI AndAlso Version = 1UI
        End Function
    End Structure

    ''' <summary>
    ''' Konstanten für Memory Mapped File Namen und Größen
    ''' </summary>
    Public NotInheritable Class SharedMemoryNames
        Public Const ConfigName As String = "Global\OpenWarp_SharedConfig"
        Public Const TelemetryName As String = "Global\OpenWarp_Telemetry"
        Public Const ConfigSize As Integer = 904
        Public Const TelemetrySize As Integer = 396
        Public Const Magic As UInteger = &H4F575052UI
        Public Const Version As UInteger = 1UI
    End Class

End Namespace