' MainForm.vb - OpenWarp Hauptfenster Logic

Imports System
Imports System.Drawing
Imports System.IO
Imports System.Windows.Forms
Imports OpenWarp.Interop

Namespace OpenWarp.UI

    Partial Public Class MainForm
        Inherits Form

        Private ReadOnly _sharedMemory As New SharedMemoryClient()
        Private ReadOnly _profileManager As ProfileManager = ProfileManager.Instance
        Private _currentProfile As GameProfile = Nothing
        Private _currentProcessId As UInteger = 0
        Private _isGameRunning As Boolean = False

        Public Sub New()
            InitializeComponent()
            InitializeCustom()
        End Sub

        Private Sub InitializeCustom()
            ' Dark Theme Farben bereits im Designer gesetzt

            ' ComboBoxen füllen
            cmbApiType.Items.AddRange([Enum].GetNames(GetType(ApiType)))
            cmbApiType.SelectedIndex = 1 ' D3D11

            cmbEdgeMode.Items.AddRange([Enum].GetNames(GetType(EdgeMode)))
            cmbEdgeMode.SelectedIndex = 0 ' Clamp

            ' Hotkey Textbox - nur Anzeige, Bearbeitung über separaten Dialog
            txtHotkey.ReadOnly = True
            txtHotkey.Text = "F8"

            ' ListBox OwnerDraw für bessere Optik
            lstProfiles.DrawMode = DrawMode.OwnerDrawFixed
            AddHandler lstProfiles.DrawItem, AddressOf LstProfiles_DrawItem
            AddHandler lstProfiles.SelectedIndexChanged, AddressOf LstProfiles_SelectedIndexChanged

            ' Event Handler
            AddHandler btnAddProfile.Click, AddressOf BtnAddProfile_Click
            AddHandler btnRemoveProfile.Click, AddressOf BtnRemoveProfile_Click
            AddHandler btnDuplicateProfile.Click, AddressOf BtnDuplicateProfile_Click
            AddHandler btnBrowseExe.Click, AddressOf BtnBrowseExe_Click
            AddHandler btnLaunch.Click, AddressOf BtnLaunch_Click
            AddHandler btnStop.Click, AddressOf BtnStop_Click
            AddHandler btnApplyConfig.Click, AddressOf BtnApplyConfig_Click
            AddHandler btnSaveProfile.Click, AddressOf BtnSaveProfile_Click
            AddHandler btnRefresh.Click, AddressOf BtnRefresh_Click
            AddHandler txtHotkey.KeyDown, AddressOf TxtHotkey_KeyDown
            AddHandler txtHotkey.MouseDown, AddressOf TxtHotkey_MouseDown
            AddHandler tmrTelemetry.Tick, AddressOf TmrTelemetry_Tick

            ' NumericUpDown Events für Live-Update
            AddHandler numSensX.ValueChanged, AddressOf Numeric_ValueChanged
            AddHandler numSensY.ValueChanged, AddressOf Numeric_ValueChanged
            AddHandler numMaxShiftX.ValueChanged, AddressOf Numeric_ValueChanged
            AddHandler numMaxShiftY.ValueChanged, AddressOf Numeric_ValueChanged
            AddHandler chkEnabled.CheckedChanged, AddressOf CheckBox_CheckedChanged
            AddHandler chkInvertY.CheckedChanged, AddressOf CheckBox_CheckedChanged
            AddHandler cmbApiType.SelectedIndexChanged, AddressOf ComboBox_SelectedIndexChanged
            AddHandler cmbEdgeMode.SelectedIndexChanged, AddressOf ComboBox_SelectedIndexChanged
            AddHandler txtGameName.TextChanged, AddressOf TextBox_TextChanged
            AddHandler txtExePath.TextChanged, AddressOf TextBox_TextChanged

            ' Shared Memory initialisieren
            If _sharedMemory.Initialize() Then
                UpdateStatus("Shared Memory verbunden")
            Else
                UpdateStatus("Shared Memory Fehler - Hook DLL nicht geladen?", Color.Orange)
            End If

            ' Profile laden
            RefreshProfileList()

            ' Telemetrie Timer starten
            tmrTelemetry.Start()
        End Sub

        ' ============================================================
        ' Profile Management
        ' ============================================================
        Private Sub RefreshProfileList()
            lstProfiles.BeginUpdate()
            lstProfiles.Items.Clear()
            For Each profile In _profileManager.GetAll()
                lstProfiles.Items.Add(profile)
            Next
            lstProfiles.EndUpdate()

            If lstProfiles.Items.Count > 0 AndAlso lstProfiles.SelectedIndex = -1 Then
                lstProfiles.SelectedIndex = 0
            End If
        End Sub

        Private Sub LstProfiles_DrawItem(sender As Object, e As DrawItemEventArgs)
            If e.Index < 0 Then Return
            Dim profile = DirectCast(lstProfiles.Items(e.Index), GameProfile)
            e.DrawBackground()
            Dim brush = If((e.State And DrawItemState.Selected) = DrawItemState.Selected,
                          Brushes.White, New SolidBrush(Color.FromArgb(230, 230, 240)))
            Dim text = $"{profile.GameName} ({profile.ApiType})"
            If profile.Enabled Then text &= " ✓"
            e.Graphics.DrawString(text, e.Font, brush, e.Bounds)
            e.DrawFocusRectangle()
        End Sub

        Private Sub LstProfiles_SelectedIndexChanged(sender As Object, e As EventArgs)
            If lstProfiles.SelectedIndex >= 0 Then
                _currentProfile = DirectCast(lstProfiles.SelectedItem, GameProfile)
                LoadProfileToUI(_currentProfile)
            Else
                _currentProfile = Nothing
                ClearProfileUI()
            End If
        End Sub

        Private Sub LoadProfileToUI(profile As GameProfile)
            txtGameName.Text = profile.GameName
            txtExePath.Text = profile.ExecutablePath
            cmbApiType.SelectedItem = profile.ApiType.ToString()
            chkEnabled.Checked = profile.Enabled
            numSensX.Value = CDec(profile.MouseSensitivityScaleX)
            numSensY.Value = CDec(profile.MouseSensitivityScaleY)
            numMaxShiftX.Value = profile.MaxShiftPixelsX
            numMaxShiftY.Value = profile.MaxShiftPixelsY
            cmbEdgeMode.SelectedItem = profile.EdgeMode.ToString()
            chkInvertY.Checked = profile.InvertY
            txtHotkey.Text = KeyCodeToString(profile.ToggleHotkey)
        End Sub

        Private Sub ClearProfileUI()
            txtGameName.Clear()
            txtExePath.Clear()
            cmbApiType.SelectedIndex = 1
            chkEnabled.Checked = False
            numSensX.Value = 0.1D
            numSensY.Value = 0.1D
            numMaxShiftX.Value = 64
            numMaxShiftY.Value = 64
            cmbEdgeMode.SelectedIndex = 0
            chkInvertY.Checked = False
            txtHotkey.Text = "F8"
        End Sub

        Private Sub BtnAddProfile_Click(sender As Object, e As EventArgs)
            Dim newProfile = GameProfile.CreateDefault("New Game", "")
            _profileManager.AddOrUpdate(newProfile)
            RefreshProfileList()
            lstProfiles.SelectedItem = newProfile
        End Sub

        Private Sub BtnRemoveProfile_Click(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then Return
            If MessageBox.Show($"Profil '{_currentProfile.GameName}' wirklich löschen?",
                              "Bestätigen", MessageBoxButtons.YesNo, MessageBoxIcon.Question) = DialogResult.Yes Then
                _profileManager.Remove(_currentProfile.GameName)
                RefreshProfileList()
            End If
        End Sub

        Private Sub BtnDuplicateProfile_Click(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then Return
            Dim copy = New GameProfile With {
                .GameName = _currentProfile.GameName & " (Copy)",
                .ExecutablePath = _currentProfile.ExecutablePath,
                .ApiType = _currentProfile.ApiType,
                .Enabled = False,
                .MouseSensitivityScaleX = _currentProfile.MouseSensitivityScaleX,
                .MouseSensitivityScaleY = _currentProfile.MouseSensitivityScaleY,
                .MaxShiftPixelsX = _currentProfile.MaxShiftPixelsX,
                .MaxShiftPixelsY = _currentProfile.MaxShiftPixelsY,
                .EdgeMode = _currentProfile.EdgeMode,
                .InvertY = _currentProfile.InvertY,
                .ToggleHotkey = _currentProfile.ToggleHotkey
            }
            _profileManager.AddOrUpdate(copy)
            RefreshProfileList()
            lstProfiles.SelectedItem = copy
        End Sub

        Private Sub BtnBrowseExe_Click(sender As Object, e As EventArgs)
            If ofdExe.ShowDialog() = DialogResult.OK Then
                txtExePath.Text = ofdExe.FileName
                If String.IsNullOrWhiteSpace(txtGameName.Text) Then
                    txtGameName.Text = Path.GetFileNameWithoutExtension(ofdExe.FileName)
                End If
            End If
        End Sub

        Private Sub BtnSaveProfile_Click(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then Return
            SaveUIToProfile(_currentProfile)
            _profileManager.AddOrUpdate(_currentProfile)
            UpdateStatus($"Profil '{_currentProfile.GameName}' gespeichert", Color.LightGreen)
        End Sub

        Private Sub SaveUIToProfile(profile As GameProfile)
            profile.GameName = txtGameName.Text.Trim()
            profile.ExecutablePath = txtExePath.Text.Trim()
            profile.ApiType = CType([Enum].Parse(GetType(ApiType), cmbApiType.SelectedItem.ToString()), ApiType)
            profile.Enabled = chkEnabled.Checked
            profile.MouseSensitivityScaleX = CSng(numSensX.Value)
            profile.MouseSensitivityScaleY = CSng(numSensY.Value)
            profile.MaxShiftPixelsX = CInt(numMaxShiftX.Value)
            profile.MaxShiftPixelsY = CInt(numMaxShiftY.Value)
            profile.EdgeMode = CType([Enum].Parse(GetType(EdgeMode), cmbEdgeMode.SelectedItem.ToString()), EdgeMode)
            profile.InvertY = chkInvertY.Checked
            profile.ToggleHotkey = StringToKeyCode(txtHotkey.Text)
        End Sub

        ' ============================================================
        ' UI -> Shared Memory Sync
        ' ============================================================
        Private Sub Numeric_ValueChanged(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then Return
            SaveUIToProfile(_currentProfile)
            PushConfigToHook()
        End Sub

        Private Sub CheckBox_CheckedChanged(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then Return
            SaveUIToProfile(_currentProfile)
            PushConfigToHook()
        End Sub

        Private Sub ComboBox_SelectedIndexChanged(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then Return
            SaveUIToProfile(_currentProfile)
            PushConfigToHook()
        End Sub

        Private Sub TextBox_TextChanged(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then Return
            ' Nicht bei jedem Tastenanschlag pushen, nur bei Focus-Verlust
        End Sub

        Private Sub BtnApplyConfig_Click(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then Return
            SaveUIToProfile(_currentProfile)
            PushConfigToHook()
            UpdateStatus("Config an Hook gesendet", Color.LightGreen)
        End Sub

        Private Sub PushConfigToHook()
            If _currentProfile Is Nothing Then Return
            Dim cfg = _currentProfile.ToSharedConfig()
            _sharedMemory.WriteConfig(cfg)
        End Sub

        ' ============================================================
        ' Game Launch / Stop
        ' ============================================================
        Private Sub BtnLaunch_Click(sender As Object, e As EventArgs)
            If _currentProfile Is Nothing Then
                MessageBox.Show("Bitte zuerst ein Profil auswählen.", "Kein Profil", MessageBoxButtons.OK, MessageBoxIcon.Warning)
                Return
            End If

            If String.IsNullOrWhiteSpace(_currentProfile.ExecutablePath) OrElse Not File.Exists(_currentProfile.ExecutablePath) Then
                MessageBox.Show("Gültigen Exe-Pfad im Profil angeben.", "Ungültiger Pfad", MessageBoxButtons.OK, MessageBoxIcon.Error)
                Return
            End If

            ' D3D11 DLL Pfad ermitteln
            Dim dllPath = Path.GetFullPath(Path.Combine(Application.StartupPath, "OpenWarp.D3D11.dll"))
            If Not File.Exists(dllPath) Then
                ' Fallback: Build Output
                dllPath = Path.GetFullPath("G:\KI Projekte\Local Projekt\OpenWarp Late-Warp\temp\build\Release\OpenWarp.D3D11\OpenWarp.D3D11.dll")
            End If

            If Not File.Exists(dllPath) Then
                MessageBox.Show($"Hook DLL nicht gefunden:{vbCrLf}{dllPath}{vbCrLf}Bitte zuerst Build ausführen.", "DLL fehlt", MessageBoxButtons.OK, MessageBoxIcon.Error)
                Return
            End If

            ' Config pushen vor Start
            SaveUIToProfile(_currentProfile)
            PushConfigToHook()

            Try
                UpdateStatus("Starte Spiel mit Injection...", Color.Yellow)
                btnLaunch.Enabled = False
                btnStop.Enabled = True

                Dim success = InjectionHelper.LaunchWithD3D11Injection(_currentProfile, dllPath, _currentProcessId)
                If success Then
                    _isGameRunning = True
                    UpdateStatus($"Spiel gestartet (PID: {_currentProcessId})", Color.LightGreen)
                Else
                    _isGameRunning = False
                    UpdateStatus("Injection fehlgeschlagen", Color.Red)
                    MessageBox.Show("DLL Injection fehlgeschlagen. Prüfen Sie Berechtigungen und Antivirus.", "Fehler", MessageBoxButtons.OK, MessageBoxIcon.Error)
                    btnLaunch.Enabled = True
                    btnStop.Enabled = False
                End If
            Catch ex As Exception
                _isGameRunning = False
                UpdateStatus($"Fehler: {ex.Message}", Color.Red)
                MessageBox.Show(ex.Message, "Fehler", MessageBoxButtons.OK, MessageBoxIcon.Error)
                btnLaunch.Enabled = True
                btnStop.Enabled = False
            End Try
        End Sub

        Private Sub BtnStop_Click(sender As Object, e As EventArgs)
            If _isGameRunning AndAlso _currentProcessId <> 0 Then
                UpdateStatus("Beende Spiel...", Color.Yellow)
                InjectionHelper.TerminateProcess(_currentProcessId)
                _isGameRunning = False
                _currentProcessId = 0
            End If

            ' Config deaktivieren
            If _currentProfile IsNot Nothing Then
                _currentProfile.Enabled = False
                chkEnabled.Checked = False
                PushConfigToHook()
            End If

            UpdateStatus("Gestoppt", Color.LightGreen)
            btnLaunch.Enabled = True
            btnStop.Enabled = False
        End Sub

        ' ============================================================
        ' Telemetrie Update
        ' ============================================================
        Private Sub TmrTelemetry_Tick(sender As Object, e As EventArgs)
            Try
                Dim tel = _sharedMemory.ReadTelemetry()
                If tel.IsValid() Then
                    UpdateTelemetryUI(tel)
                End If
            Catch ex As Exception
                Diagnostics.Debug.WriteLine($"Telemetry read error: {ex.Message}")
            End Try
        End Sub

        Private Sub UpdateTelemetryUI(tel As OpenWarpTelemetry)
            If InvokeRequired Then
                BeginInvoke(Sub() UpdateTelemetryUI(tel))
                Return
            End If

            txtRawDelta.Text = $"{tel.RawMouseDeltaX} / {tel.RawMouseDeltaY}"
            txtAppliedShift.Text = $"{tel.AppliedShiftX} / {tel.AppliedShiftY}"
            txtFrameTime.Text = $"{tel.FrameTimeMs:F2} ms"
            txtWarpTime.Text = $"{tel.WarpTimeMs:F3} ms"
            txtHookState.Text = tel.HookState.ToString()
            txtFrameCounter.Text = tel.FrameCounter.ToString()

            ' Farben basierend auf Status
            Select Case tel.HookState
                Case HookState.Hooked
                    txtHookState.ForeColor = Color.LightGreen
                Case HookState.HookFailed
                    txtHookState.ForeColor = Color.Red
                Case Else
                    txtHookState.ForeColor = Color.Orange
            End Select
        End Sub

        ' ============================================================
        ' Hotkey Handling
        ' ============================================================
        Private Sub TxtHotkey_MouseDown(sender As Object, e As MouseEventArgs)
            If e.Button = MouseButtons.Left Then
                txtHotkey.Text = "Drücken Sie eine Taste..."
                txtHotkey.ForeColor = Color.Yellow
                _waitingForHotkey = True
            End If
        End Sub

        Private _waitingForHotkey As Boolean = False

        Private Sub TxtHotkey_KeyDown(sender As Object, e As KeyEventArgs)
            If _waitingForHotkey Then
                e.SuppressKeyPress = True
                Dim keyCode = CInt(e.KeyCode)
                If keyCode >= &H70 AndAlso keyCode <= &H87 Then ' F1-F24
                    txtHotkey.Text = KeyCodeToString(keyCode)
                    txtHotkey.ForeColor = Color.White
                    If _currentProfile IsNot Nothing Then
                        _currentProfile.ToggleHotkey = keyCode
                        SaveUIToProfile(_currentProfile)
                        PushConfigToHook()
                    End If
                Else
                    txtHotkey.Text = "Nur F-Tasten (F1-F24)"
                    txtHotkey.ForeColor = Color.Red
                End If
                _waitingForHotkey = False
            End If
        End Sub

        Private Function KeyCodeToString(keyCode As Integer) As String
            If keyCode >= &H70 AndAlso keyCode <= &H87 Then
                Return "F" & (keyCode - &H70 + 1).ToString()
            End If
            Return $"0x{keyCode:X}"
        End Function

        Private Function StringToKeyCode(text As String) As Integer
            If text.StartsWith("F", StringComparison.OrdinalIgnoreCase) Then
                Dim numStr = text.Substring(1)
                If Integer.TryParse(numStr, num) AndAlso num >= 1 AndAlso num <= 24 Then
                    Return &H70 + num - 1
                End If
            End If
            Return &H77 ' Default F8
        End Function

        ' ============================================================
        ' Helpers
        ' ============================================================
        Private Sub UpdateStatus(text As String, Optional color As Color = Nothing)
            If InvokeRequired Then
                BeginInvoke(Sub() UpdateStatus(text, color))
                Return
            End If
            lblStatus.Text = text
            If color <> Color.Empty Then lblStatus.ForeColor = color
        End Sub

        Private Sub BtnRefresh_Click(sender As Object, e As EventArgs)
            _sharedMemory.Initialize()
            RefreshProfileList()
            UpdateStatus("Aktualisiert", Color.LightGreen)
        End Sub

        Protected Overrides Sub OnFormClosing(e As FormClosingEventArgs)
            tmrTelemetry.Stop()
            _sharedMemory.Dispose()
            MyBase.OnFormClosing(e)
        End Sub

    End Class

End Namespace