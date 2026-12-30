' MainForm.Designer.vb - Auto-generated Designer Code
' ACHTUNG: Nicht manuell bearbeiten - wird vom Visual Studio Designer verwaltet

<Global.Microsoft.VisualBasic.CompilerServices.DesignerGenerated()>
Partial Class MainForm
    Inherits System.Windows.Forms.Form

    'Form überschreibt Dispose, um die Komponentenliste zu bereinigen.
    <System.Diagnostics.DebuggerNonUserCode()>
    Protected Overrides Sub Dispose(ByVal disposing As Boolean)
        Try
            If disposing AndAlso components IsNot Nothing Then
                components.Dispose()
            End If
        Finally
            MyBase.Dispose(disposing)
        End Try
    End Sub

    'Von der Windows Form-Designer erforderlich
    Private components As System.ComponentModel.IContainer

    'HINWEIS: Die folgende Prozedur ist für den Windows Form-Designer erforderlich.
    'Sie kann mit dem Windows Form-Designer geändert werden.
    'Bearbeiten Sie sie nicht mit dem Code-Editor.
    <System.Diagnostics.DebuggerStepThrough()>
    Private Sub InitializeComponent()
        Me.components = New System.ComponentModel.Container()
        Me.tlpMain = New System.Windows.Forms.TableLayoutPanel()
        Me.pnlTop = New System.Windows.Forms.Panel()
        Me.lblTitle = New System.Windows.Forms.Label()
        Me.btnRefresh = New System.Windows.Forms.Button()
        Me.pnlProfiles = New System.Windows.Forms.Panel()
        Me.lstProfiles = New System.Windows.Forms.ListBox()
        Me.pnlProfileButtons = New System.Windows.Forms.Panel()
        Me.btnAddProfile = New System.Windows.Forms.Button()
        Me.btnRemoveProfile = New System.Windows.Forms.Button()
        Me.btnDuplicateProfile = New System.Windows.Forms.Button()
        Me.pnlSettings = New System.Windows.Forms.Panel()
        Me.grpProfile = New System.Windows.Forms.GroupBox()
        Me.tlpProfile = New System.Windows.Forms.TableLayoutPanel()
        Me.lblGameName = New System.Windows.Forms.Label()
        Me.txtGameName = new System.Windows.Forms.TextBox()
        Me.lblExePath = New System.Windows.Forms.Label()
        Me.txtExePath = New System.Windows.Forms.TextBox()
        Me.btnBrowseExe = New System.Windows.Forms.Button()
        Me.lblApiType = New System.Windows.Forms.Label()
        Me.cmbApiType = New System.Windows.Forms.ComboBox()
        Me.chkEnabled = New System.Windows.Forms.CheckBox()
        Me.lblSensX = New System.Windows.Forms.Label()
        Me.numSensX = New System.Windows.Forms.NumericUpDown()
        Me.lblSensY = New System.Windows.Forms.Label()
        Me.numSensY = New System.Windows.Forms.NumericUpDown()
        Me.lblMaxShiftX = New System.Windows.Forms.Label()
        Me.numMaxShiftX = New System.Windows.Forms.NumericUpDown()
        Me.lblMaxShiftY = New System.Windows.Forms.Label()
        Me.numMaxShiftY = New System.Windows.Forms.NumericUpDown()
        Me.lblEdgeMode = New System.Windows.Forms.Label()
        Me.cmbEdgeMode = New System.Windows.Forms.ComboBox()
        Me.chkInvertY = New System.Windows.Forms.CheckBox()
        Me.lblHotkey = New System.Windows.Forms.Label()
        Me.txtHotkey = New System.Windows.Forms.TextBox()
        Me.pnlTelemetry = New System.Windows.Forms.Panel()
        Me.grpTelemetry = New System.Windows.Forms.GroupBox()
        Me.tlpTelemetry = New System.Windows.Forms.TableLayoutPanel()
        Me.lblRawDelta = New System.Windows.Forms.Label()
        Me.txtRawDelta = New System.Windows.Forms.TextBox()
        Me.lblAppliedShift = New System.Windows.Forms.Label()
        Me.txtAppliedShift = New System.Windows.Forms.TextBox()
        Me.lblFrameTime = New System.Windows.Forms.Label()
        Me.txtFrameTime = New System.Windows.Forms.TextBox()
        Me.lblWarpTime = New System.Windows.Forms.Label()
        Me.txtWarpTime = New System.Windows.Forms.TextBox()
        Me.lblHookState = New System.Windows.Forms.Label()
        Me.txtHookState = New System.Windows.Forms.TextBox()
        Me.lblFrameCounter = New System.Windows.Forms.Label()
        Me.txtFrameCounter = New System.Windows.Forms.TextBox()
        Me.pnlActions = New System.Windows.Forms.Panel()
        Me.btnLaunch = New System.Windows.Forms.Button()
        Me.btnStop = New System.Windows.Forms.Button()
        Me.btnApplyConfig = New System.Windows.Forms.Button()
        Me.btnSaveProfile = New System.Windows.Forms.Button()
        Me.statusStrip = New System.Windows.Forms.StatusStrip()
        Me.lblStatus = New System.Windows.Forms.ToolStripStatusLabel()
        Me.lblVersion = New System.Windows.Forms.ToolStripStatusLabel()
        Me.tmrTelemetry = New System.Windows.Forms.Timer(Me.components)
        Me.ofdExe = New System.Windows.Forms.OpenFileDialog()
        Me.tlpMain.SuspendLayout()
        Me.pnlTop.SuspendLayout()
        Me.pnlProfiles.SuspendLayout()
        Me.pnlProfileButtons.SuspendLayout()
        Me.pnlSettings.SuspendLayout()
        Me.grpProfile.SuspendLayout()
        Me.tlpProfile.SuspendLayout()
        CType(Me.numSensX, System.ComponentModel.ISupportInitialize).BeginInit()
        CType(Me.numSensY, System.ComponentModel.ISupportInitialize).BeginInit()
        CType(Me.numMaxShiftX, System.ComponentModel.ISupportInitialize).BeginInit()
        CType(Me.numMaxShiftY, System.ComponentModel.ISupportInitialize).BeginInit()
        Me.pnlTelemetry.SuspendLayout()
        Me.grpTelemetry.SuspendLayout()
        Me.tlpTelemetry.SuspendLayout()
        Me.pnlActions.SuspendLayout()
        Me.statusStrip.SuspendLayout()
        Me.SuspendLayout()
        '
        'tlpMain
        '
        Me.tlpMain.ColumnCount = 2
        Me.tlpMain.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 280.0!))
        Me.tlpMain.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 100.0!))
        Me.tlpMain.Controls.Add(Me.pnlTop, 0, 0)
        Me.tlpMain.Controls.Add(Me.pnlProfiles, 0, 1)
        Me.tlpMain.Controls.Add(Me.pnlSettings, 1, 1)
        Me.tlpMain.Controls.Add(Me.pnlTelemetry, 1, 2)
        Me.tlpMain.Controls.Add(Me.pnlActions, 0, 2)
        Me.tlpMain.Controls.Add(Me.statusStrip, 0, 3)
        Me.tlpMain.Dock = System.Windows.Forms.DockStyle.Fill
        Me.tlpMain.Location = New System.Drawing.Point(0, 0)
        Me.tlpMain.Name = "tlpMain"
        Me.tlpMain.RowCount = 4
        Me.tlpMain.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 50.0!))
        Me.tlpMain.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 60.0!))
        Me.tlpMain.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Percent, 40.0!))
        Me.tlpMain.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 28.0!))
        Me.tlpMain.Size = New System.Drawing.Size(984, 661)
        Me.tlpMain.TabIndex = 0
        '
        'pnlTop
        '
        Me.tlpMain.SetColumnSpan(Me.pnlTop, 2)
        Me.pnlTop.Controls.Add(Me.lblTitle)
        Me.pnlTop.Controls.Add(Me.btnRefresh)
        Me.pnlTop.Dock = System.Windows.Forms.DockStyle.Fill
        Me.pnlTop.Location = New System.Drawing.Point(3, 3)
        Me.pnlTop.Name = "pnlTop"
        Me.pnlTop.Size = New System.Drawing.Size(978, 44)
        Me.pnlTop.TabIndex = 0
        '
        'lblTitle
        '
        Me.lblTitle.AutoSize = True
        Me.lblTitle.Font = New System.Drawing.Font("Segoe UI", 14.0!, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point)
        Me.lblTitle.ForeColor = System.Drawing.Color.FromArgb(CType(CType(220),Byte), CType(CType(220),Byte), CType(CType(230),Byte))
        Me.lblTitle.Location = New System.Drawing.Point(12, 9)
        Me.lblTitle.Name = "lblTitle"
        Me.lblTitle.Size = New System.Drawing.Size(180, 25)
        Me.lblTitle.TabIndex = 0
        Me.lblTitle.Text = "OpenWarp Late-Warp"
        '
        'btnRefresh
        '
        Me.btnRefresh.Anchor = CType((System.Windows.Forms.AnchorStyles.Top Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.btnRefresh.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnRefresh.Location = New System.Drawing.Point(870, 9)
        Me.btnRefresh.Name = "btnRefresh"
        Me.btnRefresh.Size = New System.Drawing.Size(96, 30)
        Me.btnRefresh.TabIndex = 1
        Me.btnRefresh.Text = "Aktualisieren"
        Me.btnRefresh.UseVisualStyleBackColor = True
        '
        'pnlProfiles
        '
        Me.pnlProfiles.Controls.Add(Me.lstProfiles)
        Me.pnlProfiles.Controls.Add(Me.pnlProfileButtons)
        Me.pnlProfiles.Dock = System.Windows.Forms.DockStyle.Fill
        Me.pnlProfiles.Location = New System.Drawing.Point(3, 53)
        Me.pnlProfiles.Name = "pnlProfiles"
        Me.pnlProfiles.Size = New System.Drawing.Size(274, 346)
        Me.pnlProfiles.TabIndex = 1
        '
        'lstProfiles
        '
        Me.lstProfiles.Dock = System.Windows.Forms.DockStyle.Fill
        Me.lstProfiles.DrawMode = System.Windows.Forms.DrawMode.OwnerDrawFixed
        Me.lstProfiles.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lstProfiles.FormattingEnabled = True
        Me.lstProfiles.ItemHeight = 22
        Me.lstProfiles.Location = New System.Drawing.Point(0, 0)
        Me.lstProfiles.Name = "lstProfiles"
        Me.lstProfiles.Size = New System.Drawing.Size(274, 304)
        Me.lstProfiles.TabIndex = 0
        '
        'pnlProfileButtons
        '
        Me.pnlProfileButtons.Controls.Add(Me.btnAddProfile)
        Me.pnlProfileButtons.Controls.Add(Me.btnRemoveProfile)
        Me.pnlProfileButtons.Controls.Add(Me.btnDuplicateProfile)
        Me.pnlProfileButtons.Dock = System.Windows.Forms.DockStyle.Bottom
        Me.pnlProfileButtons.Location = New System.Drawing.Point(0, 304)
        Me.pnlProfileButtons.Name = "pnlProfileButtons"
        Me.pnlProfileButtons.Size = New System.Drawing.Size(274, 42)
        Me.pnlProfileButtons.TabIndex = 1
        '
        'btnAddProfile
        '
        Me.btnAddProfile.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnAddProfile.Location = New System.Drawing.Point(4, 6)
        Me.btnAddProfile.Name = "btnAddProfile"
        Me.btnAddProfile.Size = New System.Drawing.Size(84, 30)
        Me.btnAddProfile.TabIndex = 0
        Me.btnAddProfile.Text = "Hinzufügen"
        Me.btnAddProfile.UseVisualStyleBackColor = True
        '
        'btnRemoveProfile
        '
        Me.btnRemoveProfile.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnRemoveProfile.Location = New System.Drawing.Point(94, 6)
        Me.btnRemoveProfile.Name = "btnRemoveProfile"
        Me.btnRemoveProfile.Size = New System.Drawing.Size(84, 30)
        Me.btnRemoveProfile.TabIndex = 1
        Me.btnRemoveProfile.Text = "Entfernen"
        Me.btnRemoveProfile.UseVisualStyleBackColor = True
        '
        'btnDuplicateProfile
        '
        Me.btnDuplicateProfile.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnDuplicateProfile.Location = New System.Drawing.Point(184, 6)
        Me.btnDuplicateProfile.Name = "btnDuplicateProfile"
        Me.btnDuplicateProfile.Size = New System.Drawing.Size(84, 30)
        Me.btnDuplicateProfile.TabIndex = 2
        Me.btnDuplicateProfile.Text = "Duplizieren"
        Me.btnDuplicateProfile.UseVisualStyleBackColor = True
        '
        'pnlSettings
        '
        Me.pnlSettings.Controls.Add(Me.grpProfile)
        Me.pnlSettings.Dock = System.Windows.Forms.DockStyle.Fill
        Me.pnlSettings.Location = New System.Drawing.Point(283, 53)
        Me.pnlSettings.Name = "pnlSettings"
        Me.pnlSettings.Padding = New System.Windows.Forms.Padding(8)
        Me.pnlSettings.Size = New System.Drawing.Size(698, 346)
        Me.pnlSettings.TabIndex = 2
        '
        'grpProfile
        '
        Me.grpProfile.Controls.Add(Me.tlpProfile)
        Me.grpProfile.Dock = System.Windows.Forms.DockStyle.Fill
        Me.grpProfile.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point)
        Me.grpProfile.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.grpProfile.Location = New System.Drawing.Point(8, 8)
        Me.grpProfile.Name = "grpProfile"
        Me.grpProfile.Padding = New System.Windows.Forms.Padding(12)
        Me.grpProfile.Size = New System.Drawing.Size(682, 330)
        Me.grpProfile.TabIndex = 0
        Me.grpProfile.TabStop = False
        Me.grpProfile.Text = "Profil-Einstellungen"
        '
        'tlpProfile
        '
        Me.tlpProfile.ColumnCount = 4
        Me.tlpProfile.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 140.0!))
        Me.tlpProfile.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 50.0!))
        Me.tlpProfile.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 140.0!))
        Me.tlpProfile.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 50.0!))
        Me.tlpProfile.Controls.Add(Me.lblGameName, 0, 0)
        Me.tlpProfile.Controls.Add(Me.txtGameName, 1, 0)
        Me.tlpProfile.Controls.Add(Me.lblExePath, 0, 1)
        Me.tlpProfile.Controls.Add(Me.txtExePath, 1, 1)
        Me.tlpProfile.Controls.Add(Me.btnBrowseExe, 3, 1)
        Me.tlpProfile.Controls.Add(Me.lblApiType, 0, 2)
        Me.tlpProfile.Controls.Add(Me.cmbApiType, 1, 2)
        Me.tlpProfile.Controls.Add(Me.chkEnabled, 2, 2)
        Me.tlpProfile.Controls.Add(Me.lblSensX, 0, 3)
        Me.tlpProfile.Controls.Add(Me.numSensX, 1, 3)
        Me.tlpProfile.Controls.Add(Me.lblSensY, 2, 3)
        Me.tlpProfile.Controls.Add(Me.numSensY, 3, 3)
        Me.tlpProfile.Controls.Add(Me.lblMaxShiftX, 0, 4)
        Me.tlpProfile.Controls.Add(Me.numMaxShiftX, 1, 4)
        Me.tlpProfile.Controls.Add(Me.lblMaxShiftY, 2, 4)
        Me.tlpProfile.Controls.Add(Me.numMaxShiftY, 3, 4)
        Me.tlpProfile.Controls.Add(Me.lblEdgeMode, 0, 5)
        Me.tlpProfile.Controls.Add(Me.cmbEdgeMode, 1, 5)
        Me.tlpProfile.Controls.Add(Me.chkInvertY, 2, 5)
        Me.tlpProfile.Controls.Add(Me.lblHotkey, 0, 6)
        Me.tlpProfile.Controls.Add(Me.txtHotkey, 1, 6)
        Me.tlpProfile.Dock = System.Windows.Forms.DockStyle.Fill
        Me.tlpProfile.Location = New System.Drawing.Point(12, 28)
        Me.tlpProfile.Name = "tlpProfile"
        Me.tlpProfile.RowCount = 8
        Me.tlpProfile.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 36.0!))
        Me.tlpProfile.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 36.0!))
        Me.tlpProfile.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.Absolute, 36.0!))
        Me.tlpProfile.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.Absolute, 36.0!))
        Me.tlpProfile.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.Absolute, 36.0!))
        Me.tlpProfile.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.Absolute, 36.0!))
        Me.tlpProfile.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.Absolute, 36.0!))
        Me.tlpProfile.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.Percent, 100.0!))
        Me.tlpProfile.Size = New System.Drawing.Size(658, 290)
        Me.tlpProfile.TabIndex = 0
        '
        'lblGameName
        '
        Me.lblGameName.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblGameName.AutoSize = True
        Me.lblGameName.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblGameName.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblGameName.Location = New System.Drawing.Point(3, 8)
        Me.lblGameName.Name = "lblGameName"
        Me.lblGameName.Size = New System.Drawing.Size(75, 20)
        Me.lblGameName.TabIndex = 0
        Me.lblGameName.Text = "Spielname"
        '
        'txtGameName
        '
        Me.txtGameName.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtGameName.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.txtGameName.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtGameName.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtGameName.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.txtGameName.Location = New System.Drawing.Point(143, 5)
        Me.txtGameName.Name = "txtGameName"
        Me.txtGameName.Size = New System.Drawing.Size(189, 27)
        Me.txtGameName.TabIndex = 1
        Me.tlpProfile.SetColumnSpan(Me.txtGameName, 3)
        '
        'lblExePath
        '
        Me.lblExePath.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblExePath.AutoSize = True
        Me.lblExePath.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblExePath.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblExePath.Location = New System.Drawing.Point(3, 44)
        Me.lblExePath.Name = "lblExePath"
        Me.lblExePath.Size = New System.Drawing.Size(58, 20)
        Me.lblExePath.TabIndex = 2
        Me.lblExePath.Text = "Exe-Pfad"
        '
        'txtExePath
        '
        Me.txtExePath.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtExePath.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.txtExePath.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtExePath.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtExePath.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.txtExePath.Location = New System.Drawing.Point(143, 41)
        Me.txtExePath.Name = "txtExePath"
        Me.txtExePath.ReadOnly = True
        Me.txtExePath.Size = New System.Drawing.Size(189, 27)
        Me.txtExePath.TabIndex = 3
        '
        'btnBrowseExe
        '
        Me.btnBrowseExe.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.btnBrowseExe.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnBrowseExe.Location = New System.Drawing.Point(478, 39)
        Me.btnBrowseExe.Name = "btnBrowseExe"
        Me.btnBrowseExe.Size = New System.Drawing.Size(90, 30)
        Me.btnBrowseExe.TabIndex = 4
        Me.btnBrowseExe.Text = "Durchsuchen"
        Me.btnBrowseExe.UseVisualStyleBackColor = True
        '
        'lblApiType
        '
        Me.lblApiType.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblApiType.AutoSize = True
        Me.lblApiType.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblApiType.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblApiType.Location = New System.Drawing.Point(3, 80)
        Me.lblApiType.Name = "lblApiType"
        Me.lblApiType.Size = New System.Drawing.Size(55, 20)
        Me.lblApiType.TabIndex = 5
        Me.lblApiType.Text = "API-Typ"
        '
        'cmbApiType
        '
        Me.cmbApiType.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.cmbApiType.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.cmbApiType.DropDownStyle = System.Windows.Forms.ComboBoxStyle.DropDownList
        Me.cmbApiType.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.cmbApiType.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.cmbApiType.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.cmbApiType.FormattingEnabled = True
        Me.cmbApiType.Location = New System.Drawing.Point(143, 77)
        Me.cmbApiType.Name = "cmbApiType"
        Me.cmbApiType.Size = New System.Drawing.Size(189, 28)
        Me.cmbApiType.TabIndex = 6
        '
        'chkEnabled
        '
        Me.chkEnabled.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.chkEnabled.AutoSize = True
        Me.chkEnabled.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.chkEnabled.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.chkEnabled.Location = New System.Drawing.Point(338, 79)
        Me.chkEnabled.Name = "chkEnabled"
        Me.chkEnabled.Size = New System.Drawing.Size(75, 24)
        Me.chkEnabled.TabIndex = 7
        Me.chkEnabled.Text = "Aktiv"
        Me.chkEnabled.UseVisualStyleBackColor = True
        '
        'lblSensX
        '
        Me.lblSensX.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblSensX.AutoSize = True
        Me.lblSensX.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblSensX.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblSensX.Location = New System.Drawing.Point(3, 116)
        Me.lblSensX.Name = "lblSensX"
        Me.lblSensX.Size = New System.Drawing.Size(115, 20)
        Me.lblSensX.TabIndex = 8
        Me.lblSensX.Text = "Maus Sens. X"
        '
        'numSensX
        '
        Me.numSensX.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.numSensX.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.numSensX.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.numSensX.DecimalPlaces = 3
        Me.numSensX.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.numSensX.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.numSensX.Increment = New Decimal(New Integer() {1, 0, 0, 196608})
        Me.numSensX.Location = New System.Drawing.Point(143, 113)
        Me.numSensX.Maximum = New Decimal(New Integer() {10, 0, 0, 0})
        Me.numSensX.Minimum = New Decimal(New Integer() {1, 0, 0, 196608})
        Me.numSensX.Name = "numSensX"
        Me.numSensX.Size = New System.Drawing.Size(189, 27)
        Me.numSensX.TabIndex = 9
        Me.numSensX.Value = New Decimal(New Integer() {1, 0, 0, 65536})
        '
        'lblSensY
        '
        Me.lblSensY.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblSensY.AutoSize = True
        Me.lblSensY.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblSensY.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblSensY.Location = New System.Drawing.Point(338, 116)
        Me.lblSensY.Name = "lblSensY"
        Me.lblSensY.Size = New System.Drawing.Size(114, 20)
        Me.lblSensY.TabIndex = 10
        Me.lblSensY.Text = "Maus Sens. Y"
        '
        'numSensY
        '
        Me.numSensY.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.numSensY.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.numSensY.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.numSensY.DecimalPlaces = 3
        Me.numSensY.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.numSensY.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.numSensY.Increment = New Decimal(New Integer() {1, 0, 0, 196608})
        Me.numSensY.Location = New System.Drawing.Point(478, 113)
        Me.numSensY.Maximum = New Decimal(New Integer() {10, 0, 0, 0})
        Me.numSensY.Minimum = New Decimal(New Integer() {1, 0, 0, 196608})
        Me.numSensY.Name = "numSensY"
        Me.numSensY.Size = New System.Drawing.Size(177, 27)
        Me.numSensY.TabIndex = 11
        Me.numSensY.Value = New Decimal(New Integer() {1, 0, 0, 65536})
        '
        'lblMaxShiftX
        '
        Me.lblMaxShiftX.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblMaxShiftX.AutoSize = True
        Me.lblMaxShiftX.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblMaxShiftX.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblMaxShiftX.Location = New System.Drawing.Point(3, 152)
        Me.lblMaxShiftX.Name = "lblMaxShiftX"
        Me.lblMaxShiftX.Size = New System.Drawing.Size(100, 20)
        Me.lblMaxShiftX.TabIndex = 12
        Me.lblMaxShiftX.Text = "Max Shift X"
        '
        'numMaxShiftX
        '
        Me.numMaxShiftX.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.numMaxShiftX.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.numMaxShiftX.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.numMaxShiftX.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.numMaxShiftX.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.numMaxShiftX.Location = New System.Drawing.Point(143, 149)
        Me.numMaxShiftX.Maximum = New Decimal(New Integer() {256, 0, 0, 0})
        Me.numMaxShiftX.Name = "numMaxShiftX"
        Me.numMaxShiftX.Size = New System.Drawing.Size(189, 27)
        Me.numMaxShiftX.TabIndex = 13
        Me.numMaxShiftX.Value = New Decimal(New Integer() {64, 0, 0, 0})
        '
        'lblMaxShiftY
        '
        Me.lblMaxShiftY.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblMaxShiftY.AutoSize = True
        Me.lblMaxShiftY.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblMaxShiftY.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblMaxShiftY.Location = New System.Drawing.Point(338, 152)
        Me.lblMaxShiftY.Name = "lblMaxShiftY"
        Me.lblMaxShiftY.Size = New System.Drawing.Size(99, 20)
        Me.lblMaxShiftY.TabIndex = 14
        Me.lblMaxShiftY.Text = "Max Shift Y"
        '
        'numMaxShiftY
        '
        Me.numMaxShiftY.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.numMaxShiftY.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.numMaxShiftY.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.numMaxShiftY.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.numMaxShiftY.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.numMaxShiftY.Location = New System.Drawing.Point(478, 149)
        Me.numMaxShiftY.Maximum = New Decimal(New Integer() {256, 0, 0, 0})
        Me.numMaxShiftY.Name = "numMaxShiftY"
        Me.numMaxShiftY.Size = New System.Drawing.Size(177, 27)
        Me.numMaxShiftY.TabIndex = 15
        Me.numMaxShiftY.Value = New Decimal(New Integer() {64, 0, 0, 0})
        '
        'lblEdgeMode
        '
        Me.lblEdgeMode.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblEdgeMode.AutoSize = True
        Me.lblEdgeMode.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblEdgeMode.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblEdgeMode.Location = New System.Drawing.Point(3, 188)
        Me.lblEdgeMode.Name = "lblEdgeMode"
        Me.lblEdgeMode.Size = New System.Drawing.Size(76, 20)
        Me.lblEdgeMode.TabIndex = 16
        Me.lblEdgeMode.Text = "Randmodus"
        '
        'cmbEdgeMode
        '
        Me.cmbEdgeMode.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.cmbEdgeMode.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.cmbEdgeMode.DropDownStyle = System.Windows.Forms.ComboBoxStyle.DropDownList
        Me.cmbEdgeMode.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.cmbEdgeMode.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.cmbEdgeMode.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.cmbEdgeMode.FormattingEnabled = True
        Me.cmbEdgeMode.Location = New System.Drawing.Point(143, 185)
        Me.cmbEdgeMode.Name = "cmbEdgeMode"
        Me.cmbEdgeMode.Size = New System.Drawing.Size(189, 28)
        Me.cmbEdgeMode.TabIndex = 17
        '
        'chkInvertY
        '
        Me.chkInvertY.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.chkInvertY.AutoSize = True
        Me.chkInvertY.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.chkInvertY.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.chkInvertY.Location = New System.Drawing.Point(338, 187)
        Me.chkInvertY.Name = "chkInvertY"
        Me.chkInvertY.Size = New System.Drawing.Size(74, 24)
        Me.chkInvertY.TabIndex = 18
        Me.chkInvertY.Text = "Invert Y"
        Me.chkInvertY.UseVisualStyleBackColor = True
        '
        'lblHotkey
        '
        Me.lblHotkey.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblHotkey.AutoSize = True
        Me.lblHotkey.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblHotkey.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblHotkey.Location = New System.Drawing.Point(3, 224)
        Me.lblHotkey.Name = "lblHotkey"
        Me.lblHotkey.Size = New System.Drawing.Size(56, 20)
        Me.lblHotkey.TabIndex = 19
        Me.lblHotkey.Text = "Hotkey"
        '
        'txtHotkey
        '
        Me.txtHotkey.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtHotkey.BackColor = System.Drawing.Color.FromArgb(CType(CType(35),Byte), CType(CType(35),Byte), CType(CType(45),Byte))
        Me.txtHotkey.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtHotkey.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtHotkey.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.txtHotkey.Location = New System.Drawing.Point(143, 221)
        Me.txtHotkey.Name = "txtHotkey"
        Me.txtHotkey.ReadOnly = True
        Me.txtHotkey.Size = New System.Drawing.Size(189, 27)
        Me.txtHotkey.TabIndex = 20
        Me.txtHotkey.Text = "F8"
        '
        'pnlTelemetry
        '
        Me.pnlTelemetry.Controls.Add(Me.grpTelemetry)
        Me.pnlTelemetry.Dock = System.Windows.Forms.DockStyle.Fill
        Me.pnlTelemetry.Location = New System.Drawing.Point(283, 405)
        Me.pnlTelemetry.Name = "pnlTelemetry"
        Me.pnlTelemetry.Padding = New System.Windows.Forms.Padding(8)
        Me.pnlTelemetry.Size = New System.Drawing.Size(698, 225)
        Me.pnlTelemetry.TabIndex = 3
        '
        'grpTelemetry
        '
        Me.grpTelemetry.Controls.Add(Me.tlpTelemetry)
        Me.grpTelemetry.Dock = System.Windows.Forms.DockStyle.Fill
        Me.grpTelemetry.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point)
        Me.grpTelemetry.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.grpTelemetry.Location = New System.Drawing.Point(8, 8)
        Me.grpTelemetry.Name = "grpTelemetry"
        Me.grpTelemetry.Padding = New System.Windows.Forms.Padding(12)
        Me.grpTelemetry.Size = New System.Drawing.Size(682, 209)
        Me.grpTelemetry.TabIndex = 0
        Me.grpTelemetry.TabStop = False
        Me.grpTelemetry.Text = "Live Telemetrie (Shared Memory)"
        '
        'tlpTelemetry
        '
        Me.tlpTelemetry.ColumnCount = 4
        Me.tlpTelemetry.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 140.0!))
        Me.tlpTelemetry.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 50.0!))
        Me.tlpTelemetry.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Absolute, 140.0!))
        Me.tlpTelemetry.ColumnStyles.Add(New System.Windows.Forms.ColumnStyle(System.Windows.Forms.SizeType.Percent, 50.0!))
        Me.tlpTelemetry.Controls.Add(Me.lblRawDelta, 0, 0)
        Me.tlpTelemetry.Controls.Add(Me.txtRawDelta, 1, 0)
        Me.tlpTelemetry.Controls.Add(Me.lblAppliedShift, 2, 0)
        Me.tlpTelemetry.Controls.Add(Me.txtAppliedShift, 3, 0)
        Me.tlpTelemetry.Controls.Add(Me.lblFrameTime, 0, 1)
        Me.tlpTelemetry.Controls.Add(Me.txtFrameTime, 1, 1)
        Me.tlpTelemetry.Controls.Add(Me.lblWarpTime, 2, 1)
        Me.tlpTelemetry.Controls.Add(Me.txtWarpTime, 3, 1)
        Me.tlpTelemetry.Controls.Add(Me.lblHookState, 0, 2)
        Me.tlpTelemetry.Controls.Add(Me.txtHookState, 1, 2)
        Me.tlpTelemetry.Controls.Add(Me.lblFrameCounter, 2, 2)
        Me.tlpTelemetry.Controls.Add(Me.txtFrameCounter, 3, 2)
        Me.tlpTelemetry.Dock = System.Windows.Forms.DockStyle.Fill
        Me.tlpTelemetry.Location = New System.Drawing.Point(12, 28)
        Me.tlpTelemetry.Name = "tlpTelemetry"
        Me.tlpTelemetry.RowCount = 4
        Me.tlpTelemetry.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 36.0!))
        Me.tlpTelemetry.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.SizeType.Absolute, 36.0!))
        Me.tlpTelemetry.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.Absolute, 36.0!))
        Me.tlpTelemetry.RowStyles.Add(New System.Windows.Forms.RowStyle(System.Windows.Forms.Percent, 100.0!))
        Me.tlpTelemetry.Size = New System.Drawing.Size(658, 169)
        Me.tlpTelemetry.TabIndex = 0
        '
        'lblRawDelta
        '
        Me.lblRawDelta.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblRawDelta.AutoSize = True
        Me.lblRawDelta.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblRawDelta.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblRawDelta.Location = New System.Drawing.Point(3, 8)
        Me.lblRawDelta.Name = "lblRawDelta"
        Me.lblRawDelta.Size = New System.Drawing.Size(95, 20)
        Me.lblRawDelta.TabIndex = 0
        Me.lblRawDelta.Text = "Raw Delta X/Y"
        '
        'txtRawDelta
        '
        Me.txtRawDelta.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtRawDelta.BackColor = System.Drawing.Color.FromArgb(CType(CType(30),Byte), CType(CType(30),Byte), CType(CType(40),Byte))
        Me.txtRawDelta.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtRawDelta.Font = New System.Drawing.Font("Consolas", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtRawDelta.ForeColor = System.Drawing.Color.FromArgb(CType(CType(180),Byte), CType(CType(230),Byte), CType(CType(180),Byte))
        Me.txtRawDelta.Location = New System.Drawing.Point(143, 5)
        Me.txtRawDelta.Name = "txtRawDelta"
        Me.txtRawDelta.ReadOnly = True
        Me.txtRawDelta.Size = New System.Drawing.Size(189, 27)
        Me.txtRawDelta.TabIndex = 1
        Me.txtRawDelta.Text = "0 / 0"
        '
        'lblAppliedShift
        '
        Me.lblAppliedShift.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblAppliedShift.AutoSize = True
        Me.lblAppliedShift.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblAppliedShift.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblAppliedShift.Location = New System.Drawing.Point(338, 8)
        Me.lblAppliedShift.Name = "lblAppliedShift"
        Me.lblAppliedShift.Size = New System.Drawing.Size(105, 20)
        Me.lblAppliedShift.TabIndex = 2
        Me.lblAppliedShift.Text = "Applied Shift"
        '
        'txtAppliedShift
        '
        Me.txtAppliedShift.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtAppliedShift.BackColor = System.Drawing.Color.FromArgb(CType(CType(30),Byte), CType(CType(30),Byte), CType(CType(40),Byte))
        Me.txtAppliedShift.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtAppliedShift.Font = New System.Drawing.Font("Consolas", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtAppliedShift.ForeColor = System.Drawing.Color.FromArgb(CType(CType(180),Byte), CType(CType(230),Byte), CType(CType(180),Byte))
        Me.txtAppliedShift.Location = New System.Drawing.Point(478, 5)
        Me.txtAppliedShift.Name = "txtAppliedShift"
        Me.txtAppliedShift.ReadOnly = True
        Me.txtAppliedShift.Size = New System.Drawing.Size(177, 27)
        Me.txtAppliedShift.TabIndex = 3
        Me.txtAppliedShift.Text = "0 / 0"
        '
        'lblFrameTime
        '
        Me.lblFrameTime.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblFrameTime.AutoSize = True
        Me.lblFrameTime.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblFrameTime.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblFrameTime.Location = New System.Drawing.Point(3, 44)
        Me.lblFrameTime.Name = "lblFrameTime"
        Me.lblFrameTime.Size = New System.Drawing.Size(78, 20)
        Me.lblFrameTime.TabIndex = 4
        Me.lblFrameTime.Text = "Frametime"
        '
        'txtFrameTime
        '
        Me.txtFrameTime.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtFrameTime.BackColor = System.Drawing.Color.FromArgb(CType(CType(30),Byte), CType(CType(30),Byte), CType(CType(40),Byte))
        Me.txtFrameTime.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtFrameTime.Font = New System.Drawing.Font("Consolas", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtFrameTime.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(180),Byte))
        Me.txtFrameTime.Location = New System.Drawing.Point(143, 41)
        Me.txtFrameTime.Name = "txtFrameTime"
        Me.txtFrameTime.ReadOnly = True
        Me.txtFrameTime.Size = New System.Drawing.Size(189, 27)
        Me.txtFrameTime.TabIndex = 5
        Me.txtFrameTime.Text = "0.00 ms"
        '
        'lblWarpTime
        '
        Me.lblWarpTime.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblWarpTime.AutoSize = True
        Me.lblWarpTime.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblWarpTime.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblWarpTime.Location = New System.Drawing.Point(338, 44)
        Me.lblWarpTime.Name = "lblWarpTime"
        Me.lblWarpTime.Size = New System.Drawing.Size(78, 20)
        Me.lblWarpTime.TabIndex = 6
        Me.lblWarpTime.Text = "Warp Time"
        '
        'txtWarpTime
        '
        Me.txtWarpTime.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtWarpTime.BackColor = System.Drawing.Color.FromArgb(CType(CType(30),Byte), CType(CType(30),Byte), CType(CType(40),Byte))
        Me.txtWarpTime.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtWarpTime.Font = New System.Drawing.Font("Consolas", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtWarpTime.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(180),Byte))
        Me.txtWarpTime.Location = New System.Drawing.Point(478, 41)
        Me.txtWarpTime.Name = "txtWarpTime"
        Me.txtWarpTime.ReadOnly = True
        Me.txtWarpTime.Size = New System.Drawing.Size(177, 27)
        Me.txtWarpTime.TabIndex = 7
        Me.txtWarpTime.Text = "0.00 ms"
        '
        'lblHookState
        '
        Me.lblHookState.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblHookState.AutoSize = True
        Me.lblHookState.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblHookState.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblHookState.Location = New System.Drawing.Point(3, 80)
        Me.lblHookState.Name = "lblHookState"
        Me.lblHookState.Size = New System.Drawing.Size(72, 20)
        Me.lblHookState.TabIndex = 8
        Me.lblHookState.Text = "Hook State"
        '
        'txtHookState
        '
        Me.txtHookState.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtHookState.BackColor = System.Drawing.Color.FromArgb(CType(CType(30),Byte), CType(CType(30),Byte), CType(CType(40),Byte))
        Me.txtHookState.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtHookState.Font = New System.Drawing.Font("Consolas", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtHookState.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(180),Byte), CType(CType(180),Byte))
        Me.txtHookState.Location = New System.Drawing.Point(143, 77)
        Me.txtHookState.Name = "txtHookState"
        Me.txtHookState.ReadOnly = True
        Me.txtHookState.Size = New System.Drawing.Size(189, 27)
        Me.txtHookState.TabIndex = 9
        Me.txtHookState.Text = "Unhooked"
        '
        'lblFrameCounter
        '
        Me.lblFrameCounter.Anchor = System.Windows.Forms.AnchorStyles.Left
        Me.lblFrameCounter.AutoSize = True
        Me.lblFrameCounter.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.lblFrameCounter.ForeColor = System.Drawing.Color.FromArgb(CType(CType(200),Byte), CType(CType(200),Byte), CType(CType(210),Byte))
        Me.lblFrameCounter.Location = New System.Drawing.Point(338, 80)
        Me.lblFrameCounter.Name = "lblFrameCounter"
        Me.lblFrameCounter.Size = New System.Drawing.Size(99, 20)
        Me.lblFrameCounter.TabIndex = 10
        Me.lblFrameCounter.Text = "Frame Counter"
        '
        'txtFrameCounter
        '
        Me.txtFrameCounter.Anchor = CType((System.Windows.Forms.AnchorStyles.Left Or System.Windows.Forms.AnchorStyles.Right), System.Windows.Forms.AnchorStyles)
        Me.txtFrameCounter.BackColor = System.Drawing.Color.FromArgb(CType(CType(30),Byte), CType(CType(30),Byte), CType(CType(40),Byte))
        Me.txtFrameCounter.BorderStyle = System.Windows.Forms.BorderStyle.FixedSingle
        Me.txtFrameCounter.Font = New System.Drawing.Font("Consolas", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.txtFrameCounter.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(180),Byte))
        Me.txtFrameCounter.Location = New System.Drawing.Point(478, 77)
        Me.txtFrameCounter.Name = "txtFrameCounter"
        Me.txtFrameCounter.ReadOnly = True
        Me.txtFrameCounter.Size = New System.Drawing.Size(177, 27)
        Me.txtFrameCounter.TabIndex = 11
        Me.txtFrameCounter.Text = "0"
        '
        'pnlActions
        '
        Me.pnlActions.Controls.Add(Me.btnLaunch)
        Me.pnlActions.Controls.Add(Me.btnStop)
        Me.pnlActions.Controls.Add(Me.btnApplyConfig)
        Me.pnlActions.Controls.Add(Me.btnSaveProfile)
        Me.pnlActions.Dock = System.Windows.Forms.DockStyle.Fill
        Me.pnlActions.Location = New System.Drawing.Point(3, 405)
        Me.pnlActions.Name = "pnlActions"
        Me.pnlActions.Padding = New System.Windows.Forms.Padding(8)
        Me.pnlActions.Size = New System.Drawing.Size(274, 225)
        Me.pnlActions.TabIndex = 4
        '
        'btnLaunch
        '
        Me.btnLaunch.BackColor = System.Drawing.Color.FromArgb(CType(CType(40),Byte), CType(CType(120),Byte), CType(CType(40),Byte))
        Me.btnLaunch.Dock = System.Windows.Forms.DockStyle.Top
        Me.btnLaunch.FlatAppearance.BorderColor = System.Drawing.Color.FromArgb(CType(CType(60),Byte), CType(CType(160),Byte), CType(CType(60),Byte))
        Me.btnLaunch.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnLaunch.Font = New System.Drawing.Font("Segoe UI", 10.0!, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point)
        Me.btnLaunch.ForeColor = System.Drawing.Color.White
        Me.btnLaunch.Location = New System.Drawing.Point(8, 8)
        Me.btnLaunch.Name = "btnLaunch"
        Me.btnLaunch.Size = New System.Drawing.Size(258, 48)
        Me.btnLaunch.TabIndex = 0
        Me.btnLaunch.Text = "Spiel starten (Injection)"
        Me.btnLaunch.UseVisualStyleBackColor = False
        '
        'btnStop
        '
        Me.btnStop.BackColor = System.Drawing.Color.FromArgb(CType(CType(120),Byte), CType(CType(40),Byte), CType(CType(40),Byte))
        Me.btnStop.Dock = System.Windows.Forms.DockStyle.Top
        Me.btnStop.FlatAppearance.BorderColor = System.Drawing.Color.FromArgb(CType(CType(160),Byte), CType(CType(60),Byte), CType(CType(60),Byte))
        Me.btnStop.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnStop.Font = New System.Drawing.Font("Segoe UI", 10.0!, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point)
        Me.btnStop.ForeColor = System.Drawing.Color.White
        Me.btnStop.Location = New System.Drawing.Point(8, 56)
        Me.btnStop.Name = "btnStop"
        Me.btnStop.Size = New System.Drawing.Size(258, 48)
        Me.btnStop.TabIndex = 1
        Me.btnStop.Text = "Stoppen / Deaktivieren"
        Me.btnStop.UseVisualStyleBackColor = False
        '
        'btnApplyConfig
        '
        Me.btnApplyConfig.Dock = System.Windows.Forms.DockStyle.Top
        Me.btnApplyConfig.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnApplyConfig.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.btnApplyConfig.Location = New System.Drawing.Point(8, 104)
        Me.btnApplyConfig.Name = "btnApplyConfig"
        Me.btnApplyConfig.Size = New System.Drawing.Size(258, 36)
        Me.btnApplyConfig.TabIndex = 2
        Me.btnApplyConfig.Text = "Config an Hook senden"
        Me.btnApplyConfig.UseVisualStyleBackColor = True
        '
        'btnSaveProfile
        '
        Me.btnSaveProfile.Dock = System.Windows.Forms.DockStyle.Top
        Me.btnSaveProfile.FlatStyle = System.Windows.Forms.FlatStyle.Flat
        Me.btnSaveProfile.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.btnSaveProfile.Location = New System.Drawing.Point(8, 140)
        Me.btnSaveProfile.Name = "btnSaveProfile"
        Me.btnSaveProfile.Size = New System.Drawing.Size(258, 36)
        Me.btnSaveProfile.TabIndex = 3
        Me.btnSaveProfile.Text = "Profil speichern"
        Me.btnSaveProfile.UseVisualStyleBackColor = True
        '
        'statusStrip
        '
        Me.tlpMain.SetColumnSpan(Me.statusStrip, 2)
        Me.statusStrip.BackColor = System.Drawing.Color.FromArgb(CType(CType(25),Byte), CType(CType(25),Byte), CType(CType(35),Byte))
        Me.statusStrip.Font = New System.Drawing.Font("Segoe UI", 9.0!)
        Me.statusStrip.Items.AddRange(New System.Windows.Forms.ToolStripItem() {Me.lblStatus, Me.lblVersion})
        Me.statusStrip.Location = New System.Drawing.Point(0, 633)
        Me.statusStrip.Name = "statusStrip"
        Me.statusStrip.Size = New System.Drawing.Size(984, 28)
        Me.statusStrip.TabIndex = 5
        Me.statusStrip.Text = "statusStrip1"
        '
        'lblStatus
        '
        Me.lblStatus.ForeColor = System.Drawing.Color.FromArgb(CType(CType(180),Byte), CType(CType(230),Byte), CType(CType(180),Byte))
        Me.lblStatus.Name = "lblStatus"
        Me.lblStatus.Size = New System.Drawing.Size(46, 22)
        Me.lblStatus.Text = "Bereit"
        '
        'lblVersion
        '
        Me.lblVersion.ForeColor = System.Drawing.Color.FromArgb(CType(CType(150),Byte), CType(CType(150),Byte), CType(CType(170),Byte))
        Me.lblVersion.Name = "lblVersion"
        Me.lblVersion.Size = New System.Drawing.Size(45, 22)
        Me.lblVersion.Text = "v1.0.0"
        '
        'tmrTelemetry
        '
        Me.tmrTelemetry.Interval = 100
        '
        'ofdExe
        '
        Me.ofdExe.Filter = "Executable Files (*.exe)|*.exe|All Files (*.*)|*.*"
        Me.ofdExe.Title = "Spiel-Executable auswählen"
        '
        'MainForm
        '
        Me.AutoScaleDimensions = New System.Drawing.SizeF(8.0!, 20.0!)
        Me.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font
        Me.BackColor = System.Drawing.Color.FromArgb(CType(CType(30),Byte), CType(CType(30),Byte), CType(CType(40),Byte))
        Me.ClientSize = New System.Drawing.Size(984, 661)
        Me.Controls.Add(Me.tlpMain)
        Me.Font = New System.Drawing.Font("Segoe UI", 9.0!, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point)
        Me.ForeColor = System.Drawing.Color.FromArgb(CType(CType(230),Byte), CType(CType(230),Byte), CType(CType(240),Byte))
        Me.MinimumSize = New System.Drawing.Size(800, 500)
        Me.Name = "MainForm"
        Me.StartPosition = System.Windows.Forms.FormStartPosition.CenterScreen
        Me.Text = "OpenWarp Late-Warp"
        Me.tlpMain.ResumeLayout(False)
        Me.tlpMain.PerformLayout()
        Me.pnlTop.ResumeLayout(False)
        Me.pnlTop.PerformLayout()
        Me.pnlProfiles.ResumeLayout(False)
        Me.pnlProfileButtons.ResumeLayout(False)
        Me.pnlSettings.ResumeLayout(False)
        Me.grpProfile.ResumeLayout(False)
        Me.tlpProfile.ResumeLayout(False)
        Me.tlpProfile.PerformLayout()
        CType(Me.numSensX, System.ComponentModel.ISupportInitialize).EndInit()
        CType(Me.numSensY, System.ComponentModel.ISupportInitialize).EndInit()
        CType(Me.numMaxShiftX, System.ComponentModel.ISupportInitialize).EndInit()
        CType(Me.numMaxShiftY, System.ComponentModel.ISupportInitialize).EndInit()
        Me.pnlTelemetry.ResumeLayout(False)
        Me.grpTelemetry.ResumeLayout(False)
        Me.tlpTelemetry.ResumeLayout(False)
        Me.tlpTelemetry.PerformLayout()
        Me.pnlActions.ResumeLayout(False)
        Me.statusStrip.ResumeLayout(False)
        Me.statusStrip.PerformLayout()
        Me.ResumeLayout(False)
        Me.PerformLayout()
    End Sub

    Friend WithEvents tlpMain As System.Windows.Forms.TableLayoutPanel
    Friend WithEvents pnlTop As System.Windows.Forms.Panel
    Friend WithEvents lblTitle As System.Windows.Forms.Label
    Friend WithEvents btnRefresh As System.Windows.Forms.Button
    Friend WithEvents pnlProfiles As System.Windows.Forms.Panel
    Friend WithEvents lstProfiles As System.Windows.Forms.ListBox
    Friend WithEvents pnlProfileButtons As System.Windows.Forms.Panel
    Friend WithEvents btnAddProfile As System.Windows.Forms.Button
    Friend WithEvents btnRemoveProfile As System.Windows.Forms.Button
    Friend WithEvents btnDuplicateProfile As System.Windows.Forms.Button
    Friend WithEvents pnlSettings As System.Windows.Forms.Panel
    Friend WithEvents grpProfile As System.Windows.Forms.GroupBox
    Friend WithEvents tlpProfile As System.Windows.Forms.TableLayoutPanel
    Friend WithEvents lblGameName As System.Windows.Forms.Label
    Friend WithEvents txtGameName As System.Windows.Forms.TextBox
    Friend WithEvents lblExePath As System.Windows.Forms.Label
    Friend WithEvents txtExePath As System.Windows.Forms.TextBox
    Friend WithEvents btnBrowseExe As System.Windows.Forms.Button
    Friend WithEvents lblApiType As System.Windows.Forms.Label
    Friend WithEvents cmbApiType As System.Windows.Forms.ComboBox
    Friend WithEvents chkEnabled As System.Windows.Forms.CheckBox
    Friend WithEvents lblSensX As System.Windows.Forms.Label
    Friend WithEvents numSensX As System.Windows.Forms.NumericUpDown
    Friend WithEvents lblSensY As System.Windows.Forms.Label
    Friend WithEvents numSensY As System.Windows.Forms.NumericUpDown
    Friend WithEvents lblMaxShiftX As System.Windows.Forms.Label
    Friend WithEvents numMaxShiftX As System.Windows.Forms.NumericUpDown
    Friend WithEvents lblMaxShiftY As System.Windows.Forms.Label
    Friend WithEvents numMaxShiftY As System.Windows.Forms.NumericUpDown
    Friend WithEvents lblEdgeMode As System.Windows.Forms.Label
    Friend WithEvents cmbEdgeMode As System.Windows.Forms.ComboBox
    Friend WithEvents chkInvertY As System.Windows.Forms.CheckBox
    Friend WithEvents lblHotkey As System.Windows.Forms.Label
    Friend WithEvents txtHotkey As System.Windows.Forms.TextBox
    Friend WithEvents pnlTelemetry As System.Windows.Forms.Panel
    Friend WithEvents grpTelemetry As System.Windows.Forms.GroupBox
    Friend WithEvents tlpTelemetry As System.Windows.Forms.TableLayoutPanel
    Friend WithEvents lblRawDelta As System.Windows.Forms.Label
    Friend WithEvents txtRawDelta As System.Windows.Forms.TextBox
    Friend WithEvents lblAppliedShift As System.Windows.Forms.Label
    Friend WithEvents txtAppliedShift As System.Windows.Forms.TextBox
    Friend WithEvents lblFrameTime As System.Windows.Forms.Label
    Friend WithEvents txtFrameTime As System.Windows.Forms.TextBox
    Friend WithEvents lblWarpTime As System.Windows.Forms.Label
    Friend WithEvents txtWarpTime As System.Windows.Forms.TextBox
    Friend WithEvents lblHookState As System.Windows.Forms.Label
    Friend WithEvents txtHookState As System.Windows.Forms.TextBox
    Friend WithEvents lblFrameCounter As System.Windows.Forms.Label
    Friend WithEvents txtFrameCounter As System.Windows.Forms.TextBox
    Friend WithEvents pnlActions As System.Windows.Forms.Panel
    Friend WithEvents btnLaunch As System.Windows.Forms.Button
    Friend WithEvents btnStop As System.Windows.Forms.Button
    Friend WithEvents btnApplyConfig As System.Windows.Forms.Button
    Friend WithEvents btnSaveProfile As System.Windows.Forms.Button
    Friend WithEvents statusStrip As System.Windows.Forms.StatusStrip
    Friend WithEvents lblStatus As System.Windows.Forms.ToolStripStatusLabel
    Friend WithEvents lblVersion As System.Windows.Forms.ToolStripStatusLabel
    Friend WithEvents tmrTelemetry As System.Windows.Forms.Timer
    Friend WithEvents ofdExe As System.Windows.Forms.OpenFileDialog
End Class