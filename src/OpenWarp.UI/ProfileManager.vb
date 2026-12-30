' ProfileManager.vb - Spiel-Profilverwaltung (JSON)

Imports System
Imports System.Collections.Generic
Imports System.IO
Imports System.Text.Json
Imports System.Text.Json.Serialization
Imports OpenWarp.Interop

Namespace OpenWarp.UI

    ''' <summary>
    ''' Repräsentiert ein Spiel-Profil mit allen Einstellungen
    /// </summary>
    Public Class GameProfile
        <JsonPropertyName("gameName")>
        Public Property GameName As String = ""

        <JsonPropertyName("executablePath")>
        Public Property ExecutablePath As String = ""

        <JsonPropertyName("apiType")>
        Public Property ApiType As ApiType = ApiType.D3D11

        <JsonPropertyName("enabled")>
        Public Property Enabled As Boolean = False

        <JsonPropertyName("mouseSensitivityScaleX")>
        Public Property MouseSensitivityScaleX As Single = 0.1F

        <JsonPropertyName("mouseSensitivityScaleY")>
        Public Property MouseSensitivityScaleY As Single = 0.1F

        <JsonPropertyName("maxShiftPixelsX")>
        Public Property MaxShiftPixelsX As Integer = 64

        <JsonPropertyName("maxShiftPixelsY")>
        Public Property MaxShiftPixelsY As Integer = 64

        <JsonPropertyName("edgeMode")>
        Public Property EdgeMode As EdgeMode = EdgeMode.Clamp

        <JsonPropertyName("invertY")>
        Public Property InvertY As Boolean = False

        <JsonPropertyName("toggleHotkey")>
        Public Property ToggleHotkey As Integer = &H77 ' VK_F8

        ''' <summary>
        ''' Erstellt ein Default-Profil
        /// </summary>
        Public Shared Function CreateDefault(name As String, exePath As String) As GameProfile
            Return New GameProfile With {
                .GameName = name,
                .ExecutablePath = exePath,
                .ApiType = ApiType.D3D11,
                .Enabled = False,
                .MouseSensitivityScaleX = 0.1F,
                .MouseSensitivityScaleY = 0.1F,
                .MaxShiftPixelsX = 64,
                .MaxShiftPixelsY = 64,
                .EdgeMode = EdgeMode.Clamp,
                .InvertY = False,
                .ToggleHotkey = &H77
            }
        End Function

        ''' <summary>
        ''' Konvertiert zu OpenWarpSharedConfig für Shared Memory
        /// </summary>
        Public Function ToSharedConfig() As OpenWarpSharedConfig
            Dim cfg = OpenWarpSharedConfig.CreateDefault()
            cfg.GameName = If(String.IsNullOrEmpty(GameName), "", GameName)
            cfg.ExecutablePath = If(String.IsNullOrEmpty(ExecutablePath), "", ExecutablePath)
            cfg.ApiType = ApiType
            cfg.Enabled = If(Enabled, 1UI, 0UI)
            cfg.ToggleHotkeyVK = CUInt(ToggleHotkey)
            cfg.MouseSensitivityScaleX = MouseSensitivityScaleX
            cfg.MouseSensitivityScaleY = MouseSensitivityScaleY
            cfg.MaxShiftPixelsX = MaxShiftPixelsX
            cfg.MaxShiftPixelsY = MaxShiftPixelsY
            cfg.EdgeMode = EdgeMode
            cfg.InvertY = If(InvertY, 1UI, 0UI)
            Return cfg
        End Function

        ''' <summary>
        ''' Lädt aus OpenWarpSharedConfig
        /// </summary>
        Public Shared Function FromSharedConfig(cfg As OpenWarpSharedConfig) As GameProfile
            Return New GameProfile With {
                .GameName = cfg.GameName,
                .ExecutablePath = cfg.ExecutablePath,
                .ApiType = cfg.ApiType,
                .Enabled = (cfg.Enabled <> 0),
                .MouseSensitivityScaleX = cfg.MouseSensitivityScaleX,
                .MouseSensitivityScaleY = cfg.MouseSensitivityScaleY,
                .MaxShiftPixelsX = cfg.MaxShiftPixelsX,
                .MaxShiftPixelsY = cfg.MaxShiftPixelsY,
                .EdgeMode = cfg.EdgeMode,
                .InvertY = (cfg.InvertY <> 0),
                .ToggleHotkey = CInt(cfg.ToggleHotkeyVK)
            }
        End Function
    End Class

    ''' <summary>
    ''' Verwaltet Profile: Laden, Speichern, CRUD
    /// </summary>
    Public NotInheritable Class ProfileManager
        Private ReadOnly _profilesPath As String
        Private ReadOnly _profiles As New Dictionary(Of String, GameProfile)(StringComparer.OrdinalIgnoreCase)
        Private ReadOnly _lock As New Object()

        Private Sub New()
            Dim basePath = "G:\KI Projekte\Local Projekt\OpenWarp Late-Warp\temp"
            _profilesPath = Path.Combine(basePath, "profiles.json")
            Load()
        End Sub

        Public Shared ReadOnly Property Instance As New ProfileManager()

        ''' <summary>
        ''' Alle Profile laden
        /// </summary>
        Public Sub Load()
            SyncLock _lock
                _profiles.Clear()
                If File.Exists(_profilesPath) Then
                    Try
                        Dim json = File.ReadAllText(_profilesPath)
                        Dim list = JsonSerializer.Deserialize(Of List(Of GameProfile))(json, JsonOptions)
                        If list IsNot Nothing Then
                            For Each p In list
                                _profiles(p.GameName) = p
                            Next
                        End If
                    Catch ex As Exception
                        Diagnostics.Debug.WriteLine($"Profile load failed: {ex.Message}")
                    End Try
                End If
            End SyncLock
        End Sub

        ''' <summary>
        ''' Profile speichern
        /// </summary>
        Public Sub Save()
            SyncLock _lock
                Try
                    Dim list = New List(Of GameProfile)(_profiles.Values)
                    Dim json = JsonSerializer.Serialize(list, JsonOptions)
                    File.WriteAllText(_profilesPath, json)
                Catch ex As Exception
                    Diagnostics.Debug.WriteLine($"Profile save failed: {ex.Message}")
                End Try
            End SyncLock
        End Sub

        ''' <summary>
        ''' Profil hinzufügen/aktualisieren
        /// </summary>
        Public Sub AddOrUpdate(profile As GameProfile)
            SyncLock _lock
                _profiles(profile.GameName) = profile
            End SyncLock
            Save()
        End Sub

        ''' <summary>
        ''' Profil löschen
        /// </summary>
        Public Sub Remove(gameName As String)
            SyncLock _lock
                _profiles.Remove(gameName)
            End SyncLock
            Save()
        End Sub

        ''' <summary>
        ''' Profil abrufen
        /// </summary>
        Public Function TryGet(gameName As String, ByRef profile As GameProfile) As Boolean
            SyncLock _lock
                Return _profiles.TryGetValue(gameName, profile)
            End SyncLock
        End Function

        ''' <summary>
        ''' Alle Profile als Liste
        /// </summary>
        Public Function GetAll() As List(Of GameProfile)
            SyncLock _lock
                Return New List(Of GameProfile)(_profiles.Values)
            End SyncLock
        End Function

        ''' <summary>
        ''' JSON Serializer Optionen
        /// </summary>
        Private Shared ReadOnly JsonOptions As New JsonSerializerOptions With {
            .WriteIndented = True,
            .PropertyNameCaseInsensitive = True,
            .Converters = { New JsonStringEnumConverter() }
        }
    End Class

End Namespace