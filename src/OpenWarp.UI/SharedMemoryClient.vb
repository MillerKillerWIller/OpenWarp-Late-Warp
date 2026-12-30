' SharedMemoryClient.vb - MemoryMappedFile Client für Shared Memory Kommunikation

Imports System
Imports System.IO
Imports System.IO.MemoryMappedFiles
Imports System.Runtime.InteropServices
Imports System.Threading
Imports OpenWarp.Interop

Namespace OpenWarp.UI

    ''' <summary>
    ''' Client für Shared Memory Kommunikation mit Hook-DLL
    /// </summary>
    Public NotInheritable Class SharedMemoryClient
        Implements IDisposable

        Private _configMap As MemoryMappedFile = Nothing
        Private _telemetryMap As MemoryMappedFile = Nothing
        Private _configAccessor As MemoryMappedViewAccessor = Nothing
        Private _telemetryAccessor As MemoryMappedViewAccessor = Nothing
        Private _disposed As Boolean = False
        Private ReadOnly _lock As New Object()

        ''' <summary>
        ''' Initialisiert Shared Memory (erstellt oder öffnet)
        /// </summary>
        Public Function Initialize() As Boolean
            SyncLock _lock
                Try
                    DisposeMaps()

                    ' Config Map erstellen/öffnen (UI schreibt, Hook liest)
                    _configMap = MemoryMappedFile.CreateOrOpen(
                        SharedMemoryNames.ConfigName,
                        SharedMemoryNames.ConfigSize,
                        MemoryMappedFileAccess.ReadWrite,
                        MemoryMappedFileOptions.None,
                        Nothing,
                        HandleInheritability.None
                    )
                    _configAccessor = _configMap.CreateViewAccessor(0, SharedMemoryNames.ConfigSize)

                    ' Telemetry Map erstellen/öffnen (Hook schreibt, UI liest)
                    _telemetryMap = MemoryMappedFile.CreateOrOpen(
                        SharedMemoryNames.TelemetryName,
                        SharedMemoryNames.TelemetrySize,
                        MemoryMappedFileAccess.ReadWrite,
                        MemoryMappedFileOptions.None,
                        Nothing,
                        HandleInheritability.None
                    )
                    _telemetryAccessor = _telemetryMap.CreateViewAccessor(0, SharedMemoryNames.TelemetrySize)

                    ' Initialisieren mit Defaults
                    WriteDefaultConfig()
                    ClearTelemetry()

                    Return True
                Catch ex As Exception
                    Diagnostics.Debug.WriteLine($"SharedMemory Initialize failed: {ex.Message}")
                    DisposeMaps()
                    Return False
                End Try
            End SyncLock
        End Function

        ''' <summary>
        ''' Schreibt Default-Config in Shared Memory
        /// </summary>
        Public Sub WriteDefaultConfig()
            SyncLock _lock
                If _configAccessor Is Nothing Then Return
                Dim cfg = OpenWarpSharedConfig.CreateDefault()
                WriteConfig(cfg)
            End SyncLock
        End Sub

        ''' <summary>
        ''' Schreibt Config-Struct in Shared Memory
        /// </summary>
        Public Sub WriteConfig(cfg As OpenWarpSharedConfig)
            SyncLock _lock
                If _configAccessor Is Nothing Then Return
                Try
                    _configAccessor.Write(0, cfg)
                Catch ex As Exception
                    Diagnostics.Debug.WriteLine($"WriteConfig failed: {ex.Message}")
                End Try
            End SyncLock
        End Sub

        ''' <summary>
        ''' Liest Config aus Shared Memory
        /// </summary>
        Public Function ReadConfig() As OpenWarpSharedConfig
            SyncLock _lock
                If _configAccessor Is Nothing Then Return OpenWarpSharedConfig.CreateDefault()
                Try
                    Dim cfg As OpenWarpSharedConfig
                    _configAccessor.Read(0, cfg)
                    Return cfg
                Catch ex As Exception
                    Diagnostics.Debug.WriteLine($"ReadConfig failed: {ex.Message}")
                    Return OpenWarpSharedConfig.CreateDefault()
                End Try
            End SyncLock
        End Function

        ''' <summary>
        ''' Liest Telemetrie aus Shared Memory
        /// </summary>
        Public Function ReadTelemetry() As OpenWarpTelemetry
            SyncLock _lock
                If _telemetryAccessor Is Nothing Then Return New OpenWarpTelemetry()
                Try
                    Dim tel As OpenWarpTelemetry
                    _telemetryAccessor.Read(0, tel)
                    Return tel
                Catch ex As Exception
                    Diagnostics.Debug.WriteLine($"ReadTelemetry failed: {ex.Message}")
                    Return New OpenWarpTelemetry()
                End Try
            End SyncLock
        End Function

        ''' <summary>
        ''' Telemetrie zurücksetzen
        /// </summary>
        Public Sub ClearTelemetry()
            SyncLock _lock
                If _telemetryAccessor Is Nothing Then Return
                Try
                    Dim tel As New OpenWarpTelemetry With {
                        .Magic = SharedMemoryNames.Magic,
                        .Version = SharedMemoryNames.Version,
                        .StructSize = CUInt(SharedMemoryNames.TelemetrySize)
                    }
                    _telemetryAccessor.Write(0, tel)
                Catch ex As Exception
                    Diagnostics.Debug.WriteLine($"ClearTelemetry failed: {ex.Message}")
                End Try
            End SyncLock
        End Sub

        ''' <summary>
        ''' Prüft ob Shared Memory verfügbar und valide ist
        /// </summary>
        Public Function IsHealthy() As Boolean
            SyncLock _lock
                If _configAccessor Is Nothing OrElse _telemetryAccessor Is Nothing Then Return False
                Try
                    Dim cfg = ReadConfig()
                    Dim tel = ReadTelemetry()
                    Return cfg.IsValid() AndAlso tel.IsValid()
                Catch
                    Return False
                End Try
            End SyncLock
        End Function

        Private Sub DisposeMaps()
            Try
                _configAccessor?.Dispose()
                _configAccessor = Nothing
            Catch : End Try
            Try
                _telemetryAccessor?.Dispose()
                _telemetryAccessor = Nothing
            Catch : End Try
            Try
                _configMap?.Dispose()
                _configMap = Nothing
            Catch : End Try
            Try
                _telemetryMap?.Dispose()
                _telemetryMap = Nothing
            Catch : End Try
        End Sub

        Public Sub Dispose() Implements IDisposable.Dispose
            If _disposed Then Return
            _disposed = True
            SyncLock _lock
                DisposeMaps()
            End SyncLock
        End Sub

    End Class

End Namespace