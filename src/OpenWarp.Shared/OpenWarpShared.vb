' OpenWarp.Shared - VB.NET mirror of OpenWarpShared.h.
' Rules: primitives only, sequential layout with natural alignment (Pack = 0), no Pack = 1.
' OpenWarpLayout.ValidateOrThrow() checks size and every offset at UI startup.

Imports System
Imports System.Collections.Generic
Imports System.Runtime.InteropServices

Namespace Shared

    Public Module OpenWarpConstants
        Public Const SharedMagic As UInteger = &H4F575052UI
        Public Const SharedVersion As UInteger = 2UI
        Public Const InputCapacity As UInteger = 2048UI

        Public Const ConfigStructSize As Integer = 128
        Public Const TelemetryStructSize As Integer = 160

        Public Const TempDir As String = "G:\KI Projekte\Local Projekt\OpenWarp Late-Warp\temp"
        Public Const TempBuildDir As String = TempDir & "\build"
        Public Const TempShaderDir As String = TempDir & "\shaders"
        Public Const TempLogDir As String = TempDir & "\logs"
        Public Const TempSubprocessDir As String = TempDir & "\tmp"
        Public Const ProfilesFile As String = TempDir & "\profiles.json"

        Public Const ConfigMapName As String = "Local\OpenWarp.Config.v1"
        Public Const TelemetryMapName As String = "Local\OpenWarp.Telemetry.v1"
        Public Const InputMapName As String = "Local\OpenWarp.Input.v1"
        Public Const HelperStopEventName As String = "Local\OpenWarp.InputHelper.Stop"
        Public Const HelperMutexName As String = "Local\OpenWarp.InputHelper.Singleton"

        Public Const VkF8 As UInteger = &H77UI
        Public Const MaxShiftLimit As Integer = 256
    End Module

    <StructLayout(LayoutKind.Sequential, Pack:=0)>
    Public Structure OpenWarpConfig
        Public Magic As UInt32
        Public Version As UInt32
        Public StructSize As UInt32
        Public HeaderReserved As UInt32
        Public Seq As UInt64
        Public UpdateCounter As UInt64
        Public Enabled As UInt32
        Public ToggleHotkeyVK As UInt32
        Public FrameStartOffsetMs As Single
        Public MouseSensitivityScaleX As Single
        Public MouseSensitivityScaleY As Single
        Public EdgeMode As UInt32
        Public MaxShiftPixelsX As Int32
        Public MaxShiftPixelsY As Int32
        Public InvertY As UInt32
        Public AutoPauseOnCursorVisible As UInt32
        Public AutoPauseOnFocusLost As UInt32
        Public Reserved0 As UInt32
        Public Reserved1 As UInt32
        Public Reserved2 As UInt32
        Public Reserved3 As UInt32
        Public Reserved4 As UInt32
        Public Reserved5 As UInt32
        Public Reserved6 As UInt32
        Public Reserved7 As UInt32
        Public Reserved8 As UInt32
        Public Reserved9 As UInt32
        Public Reserved10 As UInt32
        Public Reserved11 As UInt32
        Public Reserved12 As UInt32
    End Structure

    <StructLayout(LayoutKind.Sequential, Pack:=0)>
    Public Structure OpenWarpTelemetry
        Public Magic As UInt32
        Public Version As UInt32
        Public StructSize As UInt32
        Public HeaderReserved As UInt32
        Public Seq As UInt64
        Public FrameId As UInt64
        Public RawMouseDeltaX As Int32
        Public RawMouseDeltaY As Int32
        Public AppliedShiftX As Int32
        Public AppliedShiftY As Int32
        Public UvShiftX As Single
        Public UvShiftY As Single
        Public FrameStartOffsetMs As Single
        Public FrameTimeMs As Single
        Public PresentIntervalMs As Single
        Public PresentPreMs As Single
        Public WarpSubmitMs As Single
        Public InputSampleAgeMs As Single
        Public InputSampleCount As UInt32
        Public Flags As UInt32
        Public HookState As UInt32
        Public ApiType As UInt32
        Public CurrentProcessId As UInt32
        Public BackbufferWidth As UInt32
        Public BackbufferHeight As UInt32
        Public BackbufferFormat As UInt32
        Public LastErrorCode As UInt32
        Public LastWarningCode As UInt32
        Public InputRingWriteCount As UInt64
        Public LastInputTimestamp As UInt64
        Public Reserved0 As UInt64
        Public Reserved1 As UInt64
        Public Reserved2 As UInt64
    End Structure

    Public Enum OpenWarpEdgeMode As UInteger
        Clamp = 0UI
        Mirror = 1UI
        FadeToBlack = 2UI
    End Enum

    Public Enum OpenWarpApiType As UInteger
        Unknown = 0UI
        D3D11 = 1UI
        Vulkan = 2UI
    End Enum

    Public Enum OpenWarpHookState As UInteger
        NotLoaded = 0UI
        Initializing = 1UI
        WaitForGraphics = 2UI
        Hooked = 3UI
        Disabled = 4UI
        [Error] = 5UI
    End Enum

    Public Enum OpenWarpInputStatus As UInteger
        Stopped = 0UI
        Running = 1UI
        [Error] = 2UI
    End Enum

    Public Enum OpenWarpErrorCode As UInteger
        None = 0UI
        SharedMemoryOpen = 1UI
        SharedMemoryLayout = 2UI
        MinHookInit = 3UI
        MinHookCreate = 4UI
        MinHookEnable = 5UI
        DummyDevice = 6UI
        D3D11DeviceNull = 7UI
        BackbufferGet = 8UI
        CopyTextureCreate = 9UI
        CopySrvCreate = 10UI
        BackbufferRtvCreate = 11UI
        ShaderCompile = 12UI
        PipelineCreate = 13UI
        ConstantBufferCreate = 14UI
        WarpDraw = 15UI
        UnsupportedBackbufferFormat = 16UI
        InputMapOpen = 17UI
        InputRegister = 18UI
        InputWindow = 19UI
        DxgiLoad = 20UI
    End Enum

    Public Enum OpenWarpWarningCode As UInteger
        None = 0UI
        InputHelperMissing = 1UI
        UnsupportedBackbufferFormat = 2UI
        ResizeBuffersHookMissing = 3UI
        Present1Unavailable = 4UI
        InputAbsoluteDeviceSkipped = 5UI
        HookPartial = 6UI
    End Enum

    Public Module OpenWarpTelemetryFlags
        Public Const WarpEnabled As UInteger = 1UI << 0
        Public Const WarpApplied As UInteger = 1UI << 1
        Public Const AutoPausedCursor As UInteger = 1UI << 2
        Public Const CursorVisible As UInteger = 1UI << 3
        Public Const WindowFocused As UInteger = 1UI << 4
        Public Const HdrFormat As UInteger = 1UI << 5
        Public Const InputHelperAlive As UInteger = 1UI << 6
        Public Const MsaaResolved As UInteger = 1UI << 7
        Public Const ShiftClamped As UInteger = 1UI << 8
        Public Const RuntimeToggleOff As UInteger = 1UI << 9
    End Module

    Public Module OpenWarpShared
        Public Function CreateDefaultConfig() As OpenWarpConfig
            Dim c As New OpenWarpConfig With {
                .Magic = OpenWarpConstants.SharedMagic,
                .Version = OpenWarpConstants.SharedVersion,
                .StructSize = CUInt(OpenWarpConstants.ConfigStructSize),
                .UpdateCounter = 1UL,
                .Enabled = 1UI,
                .ToggleHotkeyVK = OpenWarpConstants.VkF8,
                .FrameStartOffsetMs = 8.0F,
                .MouseSensitivityScaleX = 0.10F,
                .MouseSensitivityScaleY = 0.10F,
                .EdgeMode = CUInt(OpenWarpEdgeMode.Clamp),
                .MaxShiftPixelsX = 160,
                .MaxShiftPixelsY = 120,
                .InvertY = 0UI,
                .AutoPauseOnCursorVisible = 1UI,
                .AutoPauseOnFocusLost = 1UI
            }
            Return c
        End Function

        Public Function ClampConfig(ByVal c As OpenWarpConfig) As OpenWarpConfig
            c.Magic = OpenWarpConstants.SharedMagic
            c.Version = OpenWarpConstants.SharedVersion
            c.StructSize = CUInt(OpenWarpConstants.ConfigStructSize)
            c.HeaderReserved = 0UI
            If c.ToggleHotkeyVK = 0UI OrElse c.ToggleHotkeyVK > &HFEUI Then c.ToggleHotkeyVK = OpenWarpConstants.VkF8
            If Single.IsNaN(c.FrameStartOffsetMs) Then c.FrameStartOffsetMs = 8.0F
            c.FrameStartOffsetMs = Math.Clamp(c.FrameStartOffsetMs, 0.0F, 50.0F)
            If Single.IsNaN(c.MouseSensitivityScaleX) Then c.MouseSensitivityScaleX = 0.1F
            If Single.IsNaN(c.MouseSensitivityScaleY) Then c.MouseSensitivityScaleY = 0.1F
            c.MouseSensitivityScaleX = Math.Clamp(c.MouseSensitivityScaleX, 0.001F, 10.0F)
            c.MouseSensitivityScaleY = Math.Clamp(c.MouseSensitivityScaleY, 0.001F, 10.0F)
            If c.EdgeMode > CUInt(OpenWarpEdgeMode.FadeToBlack) Then c.EdgeMode = CUInt(OpenWarpEdgeMode.Clamp)
            c.MaxShiftPixelsX = Math.Clamp(c.MaxShiftPixelsX, 0, OpenWarpConstants.MaxShiftLimit)
            c.MaxShiftPixelsY = Math.Clamp(c.MaxShiftPixelsY, 0, OpenWarpConstants.MaxShiftLimit)
            c.InvertY = If(c.InvertY <> 0UI, 1UI, 0UI)
            c.AutoPauseOnCursorVisible = If(c.AutoPauseOnCursorVisible <> 0UI, 1UI, 0UI)
            c.AutoPauseOnFocusLost = If(c.AutoPauseOnFocusLost <> 0UI, 1UI, 0UI)
            c.Enabled = If(c.Enabled <> 0UI, 1UI, 0UI)
            Return c
        End Function

        Public Function IsValidHeader(ByVal magic As UInteger, ByVal version As UInteger, ByVal structSize As UInteger, ByVal expectedSize As Integer) As Boolean
            Return magic = OpenWarpConstants.SharedMagic AndAlso version = OpenWarpConstants.SharedVersion AndAlso structSize = CUInt(expectedSize)
        End Function
    End Module

    Public Module OpenWarpLayout
        Private Sub CheckOffset(Of T)(ByVal expected As Integer, ByVal fieldName As String, ByVal errors As List(Of String))
            Try
                Dim actual As Integer = Marshal.OffsetOf(Of T)(fieldName).ToInt32()
                If actual <> expected Then
                    errors.Add($"{GetType(T).Name}.{fieldName}: erwartet {expected}, tatsächlich {actual}")
                End If
            Catch ex As Exception
                errors.Add($"{GetType(T).Name}.{fieldName}: Offset nicht prüfbar ({ex.Message})")
            End Try
        End Sub

        Public Sub ValidateOrThrow()
            Dim errors As New List(Of String)()

            Dim cfgSize = Marshal.SizeOf(Of OpenWarpConfig)()
            If cfgSize <> OpenWarpConstants.ConfigStructSize Then errors.Add($"OpenWarpConfig: Größe {cfgSize}, erwartet {OpenWarpConstants.ConfigStructSize}")
            CheckOffset(Of OpenWarpConfig)(0, "Magic", errors)
            CheckOffset(Of OpenWarpConfig)(4, "Version", errors)
            CheckOffset(Of OpenWarpConfig)(8, "StructSize", errors)
            CheckOffset(Of OpenWarpConfig)(12, "HeaderReserved", errors)
            CheckOffset(Of OpenWarpConfig)(16, "Seq", errors)
            CheckOffset(Of OpenWarpConfig)(24, "UpdateCounter", errors)
            CheckOffset(Of OpenWarpConfig)(32, "Enabled", errors)
            CheckOffset(Of OpenWarpConfig)(36, "ToggleHotkeyVK", errors)
            CheckOffset(Of OpenWarpConfig)(40, "FrameStartOffsetMs", errors)
            CheckOffset(Of OpenWarpConfig)(44, "MouseSensitivityScaleX", errors)
            CheckOffset(Of OpenWarpConfig)(48, "MouseSensitivityScaleY", errors)
            CheckOffset(Of OpenWarpConfig)(52, "EdgeMode", errors)
            CheckOffset(Of OpenWarpConfig)(56, "MaxShiftPixelsX", errors)
            CheckOffset(Of OpenWarpConfig)(60, "MaxShiftPixelsY", errors)
            CheckOffset(Of OpenWarpConfig)(64, "InvertY", errors)
            CheckOffset(Of OpenWarpConfig)(68, "AutoPauseOnCursorVisible", errors)
            CheckOffset(Of OpenWarpConfig)(72, "AutoPauseOnFocusLost", errors)
            CheckOffset(Of OpenWarpConfig)(76, "Reserved0", errors)
            CheckOffset(Of OpenWarpConfig)(124, "Reserved12", errors)

            Dim teleSize = Marshal.SizeOf(Of OpenWarpTelemetry)()
            If teleSize <> OpenWarpConstants.TelemetryStructSize Then errors.Add($"OpenWarpTelemetry: Größe {teleSize}, erwartet {OpenWarpConstants.TelemetryStructSize}")
            CheckOffset(Of OpenWarpTelemetry)(0, "Magic", errors)
            CheckOffset(Of OpenWarpTelemetry)(4, "Version", errors)
            CheckOffset(Of OpenWarpTelemetry)(8, "StructSize", errors)
            CheckOffset(Of OpenWarpTelemetry)(12, "HeaderReserved", errors)
            CheckOffset(Of OpenWarpTelemetry)(16, "Seq", errors)
            CheckOffset(Of OpenWarpTelemetry)(24, "FrameId", errors)
            CheckOffset(Of OpenWarpTelemetry)(32, "RawMouseDeltaX", errors)
            CheckOffset(Of OpenWarpTelemetry)(36, "RawMouseDeltaY", errors)
            CheckOffset(Of OpenWarpTelemetry)(40, "AppliedShiftX", errors)
            CheckOffset(Of OpenWarpTelemetry)(44, "AppliedShiftY", errors)
            CheckOffset(Of OpenWarpTelemetry)(48, "UvShiftX", errors)
            CheckOffset(Of OpenWarpTelemetry)(52, "UvShiftY", errors)
            CheckOffset(Of OpenWarpTelemetry)(56, "FrameStartOffsetMs", errors)
            CheckOffset(Of OpenWarpTelemetry)(60, "FrameTimeMs", errors)
            CheckOffset(Of OpenWarpTelemetry)(64, "PresentIntervalMs", errors)
            CheckOffset(Of OpenWarpTelemetry)(68, "PresentPreMs", errors)
            CheckOffset(Of OpenWarpTelemetry)(72, "WarpSubmitMs", errors)
            CheckOffset(Of OpenWarpTelemetry)(76, "InputSampleAgeMs", errors)
            CheckOffset(Of OpenWarpTelemetry)(80, "InputSampleCount", errors)
            CheckOffset(Of OpenWarpTelemetry)(84, "Flags", errors)
            CheckOffset(Of OpenWarpTelemetry)(88, "HookState", errors)
            CheckOffset(Of OpenWarpTelemetry)(92, "ApiType", errors)
            CheckOffset(Of OpenWarpTelemetry)(96, "CurrentProcessId", errors)
            CheckOffset(Of OpenWarpTelemetry)(100, "BackbufferWidth", errors)
            CheckOffset(Of OpenWarpTelemetry)(104, "BackbufferHeight", errors)
            CheckOffset(Of OpenWarpTelemetry)(108, "BackbufferFormat", errors)
            CheckOffset(Of OpenWarpTelemetry)(112, "LastErrorCode", errors)
            CheckOffset(Of OpenWarpTelemetry)(116, "LastWarningCode", errors)
            CheckOffset(Of OpenWarpTelemetry)(120, "InputRingWriteCount", errors)
            CheckOffset(Of OpenWarpTelemetry)(128, "LastInputTimestamp", errors)
            CheckOffset(Of OpenWarpTelemetry)(136, "Reserved0", errors)
            CheckOffset(Of OpenWarpTelemetry)(144, "Reserved1", errors)
            CheckOffset(Of OpenWarpTelemetry)(152, "Reserved2", errors)

            If errors.Count > 0 Then
                Throw New InvalidOperationException("Shared-Memory-Layout weicht vom C++-Header ab:" & Environment.NewLine & String.Join(Environment.NewLine, errors))
            End If
        End Sub
    End Module

End Namespace
