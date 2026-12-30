' InjectionHelper.vb - DLL Injection & Process Management

Imports System
Imports System.Diagnostics
Imports System.IO
Imports System.Runtime.InteropServices
Imports System.Text
Imports OpenWarp.Interop

Namespace OpenWarp.UI

    ''' <summary>
    ''' Hilfsklasse für DLL Injection und Prozess-Management
    /// </summary>
    Public NotInheritable Class InjectionHelper

        ' Windows API Imports
        <DllImport("kernel32.dll", SetLastError:=True, CharSet:=CharSet.Auto)>
        Private Shared Function CreateProcess(
            lpApplicationName As String,
            lpCommandLine As StringBuilder,
            lpProcessAttributes As IntPtr,
            lpThreadAttributes As IntPtr,
            bInheritHandles As Boolean,
            dwCreationFlags As UInteger,
            lpEnvironment As IntPtr,
            lpCurrentDirectory As String,
            ByRef lpStartupInfo As STARTUPINFO,
            ByRef lpProcessInformation As PROCESS_INFORMATION
        ) As Boolean
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function OpenProcess(
            dwDesiredAccess As UInteger,
            bInheritHandle As Boolean,
            dwProcessId As UInteger
        ) As IntPtr
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function VirtualAllocEx(
            hProcess As IntPtr,
            lpAddress As IntPtr,
            dwSize As IntPtr,
            flAllocationType As UInteger,
            flProtect As UInteger
        ) As IntPtr
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function WriteProcessMemory(
            hProcess As IntPtr,
            lpBaseAddress As IntPtr,
            lpBuffer As Byte(),
            nSize As IntPtr,
            ByRef lpNumberOfBytesWritten As IntPtr
        ) As Boolean
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function CreateRemoteThread(
            hProcess As IntPtr,
            lpThreadAttributes As IntPtr,
            dwStackSize As IntPtr,
            lpStartAddress As IntPtr,
            lpParameter As IntPtr,
            dwCreationFlags As UInteger,
            lpThreadId As IntPtr
        ) As IntPtr
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function GetModuleHandle(lpModuleName As String) As IntPtr
        End Function

        <DllImport("kernel32.dll", SetLastError:=True, CharSet:=CharSet.Ansi)>
        Private Shared Function GetProcAddress(hModule As IntPtr, lpProcName As String) As IntPtr
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function WaitForSingleObject(hHandle As IntPtr, dwMilliseconds As UInteger) As UInteger
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function CloseHandle(hObject As IntPtr) As Boolean
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function GetExitCodeProcess(hProcess As IntPtr, ByRef lpExitCode As UInteger) As Boolean
        End Function

        <DllImport("kernel32.dll", SetLastError:=True, CharSet:=CharSet.Auto)>
        Private Shared Function GetModuleFileNameEx(hProcess As IntPtr, hModule As IntPtr, lpBaseName As StringBuilder, nSize As UInteger) As UInteger
        End Function

        <DllImport("psapi.dll", SetLastError:=True)>
        Private Shared Function EnumProcessModulesEx(
            hProcess As IntPtr,
            lphModule As IntPtr(),
            cb As UInteger,
            ByRef lpcbNeeded As UInteger,
            dwFilterFlag As UInteger
        ) As Boolean
        End Function

        <StructLayout(LayoutKind.Sequential, CharSet:=CharSet.Auto)>
        Private Structure STARTUPINFO
            Public cb As UInteger
            Public lpReserved As String
            Public lpDesktop As String
            Public lpTitle As String
            Public dwX As UInteger
            Public dwY As UInteger
            Public dwXSize As UInteger
            Public dwYSize As UInteger
            Public dwXCountChars As UInteger
            Public dwYCountChars As UInteger
            Public dwFillAttribute As UInteger
            Public dwFlags As UInteger
            Public wShowWindow As UShort
            Public cbReserved2 As UShort
            Public lpReserved2 As IntPtr
            Public hStdInput As IntPtr
            Public hStdOutput As IntPtr
            Public hStdError As IntPtr
        End Structure

        <StructLayout(LayoutKind.Sequential)>
        Private Structure PROCESS_INFORMATION
            Public hProcess As IntPtr
            Public hThread As IntPtr
            Public dwProcessId As UInteger
            Public dwThreadId As UInteger
        End Structure

        Private Const PROCESS_ALL_ACCESS As UInteger = &H1F0FFF
        Private Const MEM_COMMIT As UInteger = &H1000
        Private Const MEM_RESERVE As UInteger = &H2000
        Private Const PAGE_READWRITE As UInteger = &H4
        Private Const CREATE_SUSPENDED As UInteger = &H4
        Private Const INFINITE As UInteger = &HFFFFFFFF
        Private Const LIST_MODULES_64BIT As UInteger = &H80

        ''' <summary>
        ''' Startet Spiel mit D3D11 Hook Injection
        /// </summary>
        Public Shared Function LaunchWithD3D11Injection(
            profile As GameProfile,
            dllPath As String,
            ByRef processId As UInteger
        ) As Boolean
            If Not File.Exists(profile.ExecutablePath) Then
                Return False
            End If
            If Not File.Exists(dllPath) Then
                Return False
            End If

            ' Anti-Check: Bekannte Anti-Cheat Prozesse blockieren
            If IsKnownAntiCheatProcess(profile.ExecutablePath) Then
                Throw New InvalidOperationException("Anti-Cheat geschütztes Spiel erkannt. OpenWarp funktioniert nur mit Offline-Singleplayer-Spielen.")
            End If

            Dim si As New STARTUPINFO()
            si.cb = CUInt(Marshal.SizeOf(si))
            Dim pi As New PROCESS_INFORMATION()

            ' Command Line bauen
            Dim cmdLine As New StringBuilder()
            cmdLine.Append(""""c).Append(profile.ExecutablePath).Append(""""c)

            ' Working Directory
            Dim workDir = Path.GetDirectoryName(profile.ExecutablePath)
            If String.IsNullOrEmpty(workDir) Then workDir = Environment.CurrentDirectory

            ' Prozess im Suspended State starten
            Dim flags = CREATE_SUSPENDED
            If Not CreateProcess(
                Nothing,
                cmdLine,
                IntPtr.Zero,
                IntPtr.Zero,
                False,
                flags,
                IntPtr.Zero,
                workDir,
                si,
                pi
            ) Then
                Return False
            End If

            Try
                processId = pi.dwProcessId

                ' DLL Pfad in Zielprozess schreiben
                Dim dllBytes = Encoding.Unicode.GetBytes(dllPath & vbNullChar)
                Dim remoteMem = VirtualAllocEx(
                    pi.hProcess,
                    IntPtr.Zero,
                    CType(dllBytes.Length, IntPtr),
                    MEM_COMMIT Or MEM_RESERVE,
                    PAGE_READWRITE
                )

                If remoteMem = IntPtr.Zero Then
                    Return False
                End If

                Dim bytesWritten As IntPtr
                If Not WriteProcessMemory(pi.hProcess, remoteMem, dllBytes, CType(dllBytes.Length, IntPtr), bytesWritten) Then
                    Return False
                End If

                ' LoadLibraryW Adresse holen
                Dim hKernel32 = GetModuleHandle("kernel32.dll")
                Dim pLoadLibrary = GetProcAddress(hKernel32, "LoadLibraryW")
                If pLoadLibrary = IntPtr.Zero Then
                    Return False
                End If

                ' Remote Thread erstellen für LoadLibrary
                Dim hThread = CreateRemoteThread(
                    pi.hProcess,
                    IntPtr.Zero,
                    IntPtr.Zero,
                    pLoadLibrary,
                    remoteMem,
                    0,
                    IntPtr.Zero
                )

                If hThread = IntPtr.Zero Then
                    Return False
                End If

                ' Warten bis DLL geladen
                WaitForSingleObject(hThread, 5000)
                CloseHandle(hThread)

                ' Hauptthread fortsetzen
                ResumeThread(pi.hThread)

                Return True
            Finally
                CloseHandle(pi.hProcess)
                CloseHandle(pi.hThread)
            End Try
        End Function

        <DllImport("kernel32.dll", SetLastError:=True)>
        Private Shared Function ResumeThread(hThread As IntPtr) As UInteger
        End Function

        ''' <summary>
        ''' Prüft ob bekannter Anti-Cheat Prozess
        /// </summary>
        Public Shared Function IsKnownAntiCheatProcess(exePath As String) As Boolean
            Dim fileName = Path.GetFileNameWithoutExtension(exePath).ToLowerInvariant()
            Dim knownAntiCheat = New HashSet(Of String)(StringComparer.OrdinalIgnoreCase) From {
                "easyanticheat", "battleye", "eac", "be", "vgk", "vanguard",
                "fairfight", "punkbuster", "warden", "nprotect", "gameguard",
                "xigncode", "npro", "ace", "anticheat", "eac_launcher"
            }
            Return knownAntiCheat.Contains(fileName)
        End Function

        ''' <summary>
        ''' Prüft ob Prozess geladene Anti-Cheat Module hat
        /// </summary>
        Public Shared Function HasAntiCheatModules(processId As UInteger) As Boolean
            Dim hProcess = OpenProcess(&H400 Or &H10, False, processId) ' QUERY_LIMITED_INFORMATION | VM_READ
            If hProcess = IntPtr.Zero Then Return False

            Try
                Dim modules(1023) As IntPtr
                Dim cbNeeded As UInteger
                If Not EnumProcessModulesEx(hProcess, modules, CUInt(modules.Length * IntPtr.Size), cbNeeded, LIST_MODULES_64BIT) Then
                    Return False
                End Dim

                Dim count = cbNeeded \ IntPtr.Size
                Dim knownAntiCheatModules = New HashSet(Of String)(StringComparer.OrdinalIgnoreCase) From {
                    "easyanticheat_x64.dll", "easyanticheat.dll",
                    "battleye.dll", "beclient.dll",
                    "vgk.dll", "vanguard.dll",
                    "nprotect.dll", "gameguard.dll",
                    "xigncode.dll", "npauth.dll",
                    "ace.dll", "anticheat.dll"
                }

                For i = 0 To count - 1
                    Dim sb As New StringBuilder(260)
                    GetModuleFileNameEx(hProcess, modules(i), sb, 260)
                    Dim modName = Path.GetFileName(sb.ToString()).ToLowerInvariant()
                    If knownAntiCheatModules.Contains(modName) Then
                        Return True
                    End If
                Next

                Return False
            Finally
                CloseHandle(hProcess)
            End Try
        End Function

        ''' <summary>
        ''' Beendet Prozess sauber
        /// </summary>
        Public Shared Sub TerminateProcess(processId As UInteger)
            Dim hProcess = OpenProcess(&H1, False, processId) ' PROCESS_TERMINATE
            If hProcess <> IntPtr.Zero Then
                Try
                    NativeMethods.TerminateProcess(hProcess, 0)
                Finally
                    CloseHandle(hProcess)
                End Try
            End If
        End Sub

        ''' <summary>
        ''' Wartet auf Prozessende
        /// </summary>
        Public Shared Function WaitForProcessExit(processId As UInteger, timeoutMs As Integer) As Boolean
            Dim hProcess = OpenProcess(&H400 Or &H100000, False, processId) ' SYNCHRONIZE | QUERY_LIMITED_INFORMATION
            If hProcess = IntPtr.Zero Then Return True

            Try
                Dim result = WaitForSingleObject(hProcess, CUInt(timeoutMs))
                Return result = 0 ' WAIT_OBJECT_0
            Finally
                CloseHandle(hProcess)
            End Try
        End Function

    End Class

    ''' <summary>
    ''' Zusätzliche Native Methods
    /// </summary>
    Friend NotInheritable Class NativeMethods
        <DllImport("kernel32.dll", SetLastError:=True)>
        Public Shared Function TerminateProcess(hProcess As IntPtr, uExitCode As UInteger) As Boolean
        End Function
    End Class

End Namespace