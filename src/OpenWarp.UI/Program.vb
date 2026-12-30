' Program.vb - OpenWarp UI Entry Point

Imports System
Imports System.Windows.Forms
Imports System.Threading

Namespace OpenWarp.UI

    Friend NotInheritable Class Program

        ''' <summary>
        ''' Haupt-Einstiegspunkt der Anwendung.
        /// </summary>
        <STAThread>
        Shared Sub Main()
            ' High DPI Awareness (Per-Monitor v2)
            Application.SetHighDpiMode(HighDpiMode.PerMonitorV2)

            ' Unbehandelte Exceptions loggen
            AddHandler Application.ThreadException, AddressOf OnThreadException
            AddHandler AppDomain.CurrentDomain.UnhandledException, AddressOf OnUnhandledException

            ' Visual Styles aktivieren
            Application.EnableVisualStyles()
            Application.SetCompatibleTextRenderingDefault(False)

            ' Single Instance Check
            Using mutex As New Mutex(True, "Global\OpenWarp_UI_Singleton", createdNew)
                If Not createdNew Then
                    MessageBox.Show("OpenWarp läuft bereits.", "OpenWarp", MessageBoxButtons.OK, MessageBoxIcon.Information)
                    Return
                End If

                ' Temp-Verzeichnis sicherstellen
                EnsureTempDirectory()

                ' Hauptformular starten
                Application.Run(New MainForm())
            End Using
        End Sub

        Private Shared Sub EnsureTempDirectory()
            Try
                Dim tempPath As String = "G:\KI Projekte\Local Projekt\OpenWarp Late-Warp\temp"
                If Not IO.Directory.Exists(tempPath) Then
                    IO.Directory.CreateDirectory(tempPath)
                End If
                IO.Directory.CreateDirectory(IO.Path.Combine(tempPath, "logs"))
                IO.Directory.CreateDirectory(IO.Path.Combine(tempPath, "shaders"))
                IO.Directory.CreateDirectory(IO.Path.Combine(tempPath, "build"))

                ' TMP/TEMP für Subprozesse umleiten
                Environment.SetEnvironmentVariable("TMP", tempPath, EnvironmentVariableTarget.Process)
                Environment.SetEnvironmentVariable("TEMP", tempPath, EnvironmentVariableTarget.Process)
            Catch ex As Exception
                ' Nicht kritisch - nur loggen
                Diagnostics.Debug.WriteLine($"Temp directory setup failed: {ex.Message}")
            End Try
        End Sub

        Private Shared Sub OnThreadException(sender As Object, e As ThreadExceptionEventArgs)
            LogException(e.Exception, "ThreadException")
            MessageBox.Show($"Ein unbehandelter Fehler ist aufgetreten:{vbCrLf}{e.Exception.Message}",
                           "OpenWarp Fehler", MessageBoxButtons.OK, MessageBoxIcon.Error)
        End Sub

        Private Shared Sub OnUnhandledException(sender As Object, e As UnhandledExceptionEventArgs)
            Dim ex = TryCast(e.ExceptionObject, Exception)
            If ex IsNot Nothing Then
                LogException(ex, "UnhandledException")
            End If
        End Sub

        Private Shared Sub LogException(ex As Exception, source As String)
            Try
                Dim logPath = IO.Path.Combine("G:\KI Projekte\Local Projekt\OpenWarp Late-Warp\temp\logs", $"OpenWarp_UI_{DateTime.Now:yyyyMMdd}.log")
                IO.File.AppendAllText(logPath, $"[{DateTime.Now:yyyy-MM-dd HH:mm:ss}] {source}: {ex}{vbCrLf}")
            Catch
                ' Ignore logging errors
            End Try
        End Sub

    End Class

End Namespace