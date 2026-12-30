// Temporary end-to-end test driver for OpenWarp (not shipped).
// Starts InputHelper + TestScene, injects OpenWarp.D3D11.dll suspended, drives mouse/keys/resize,
// and validates shared-memory telemetry.

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <dxgiformat.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "OpenWarpShared.h"

using namespace OpenWarp;

namespace {

const std::wstring kRoot = L"G:\\KI Projekte\\Local Projekt\\OpenWarp Late-Warp";
const std::wstring kHelperExe = kRoot + L"\\temp\\build\\Release\\OpenWarp.InputHelper\\OpenWarp.InputHelper.exe";
const std::wstring kSceneExe = kRoot + L"\\temp\\build\\Release\\OpenWarp.TestScene\\OpenWarp.TestScene.exe";
const std::wstring kDllPath = kRoot + L"\\temp\\build\\Release\\OpenWarp.D3D11\\OpenWarp.D3D11.dll";

int g_failures = 0;
HANDLE g_configMap = nullptr;
OpenWarpConfig* g_configView = nullptr;

void CloseConfig() {
    if (g_configView) { UnmapViewOfFile(g_configView); g_configView = nullptr; }
    if (g_configMap) { CloseHandle(g_configMap); g_configMap = nullptr; }
}

void Check(bool cond, const char* name, const std::string& detail = {}) {
    wprintf(L"CHECK %-34hs %s %hs\n", name, cond ? L"PASS" : L"FAIL", detail.c_str());
    if (!cond) ++g_failures;
}

uint64_t QpcNow() {
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    return static_cast<uint64_t>(now.QuadPart);
}

double MsSince(uint64_t start) {
    LARGE_INTEGER f{};
    QueryPerformanceFrequency(&f);
    return static_cast<double>(QpcNow() - start) * 1000.0 / static_cast<double>(f.QuadPart);
}

void SleepMs(int ms) { Sleep(static_cast<DWORD>(ms)); }

bool ProcessAlive(HANDLE h) {
    return h && WaitForSingleObject(h, 0) == WAIT_TIMEOUT;
}

struct Child {
    PROCESS_INFORMATION pi{};
    bool valid = false;
    void Close() {
        if (pi.hThread) { CloseHandle(pi.hThread); pi.hThread = nullptr; }
        if (pi.hProcess) { CloseHandle(pi.hProcess); pi.hProcess = nullptr; }
        valid = false;
    }
    ~Child() { Close(); }
};

bool StartProcess(const std::wstring& exe, const std::wstring& args, DWORD flags, Child& out) {
    std::wstring cmd = L"\"" + exe + L"\"";
    if (!args.empty()) cmd += L" " + args;
    std::vector<wchar_t> mutableCmd(cmd.begin(), cmd.end());
    mutableCmd.push_back(L'\0');
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    if (!CreateProcessW(exe.c_str(), mutableCmd.data(), nullptr, nullptr, FALSE, flags, nullptr, nullptr, &si, &out.pi)) {
        wprintf(L"CreateProcess failed (%lu): %ls\n", GetLastError(), exe.c_str());
        return false;
    }
    out.valid = true;
    return true;
}

void StopProcess(Child& child) {
    if (!child.valid) return;
    if (ProcessAlive(child.pi.hProcess)) {
        TerminateProcess(child.pi.hProcess, 0);
        WaitForSingleObject(child.pi.hProcess, 2000);
    }
    child.Close();
}

bool StartHelper(Child& helper) {
    if (!StartProcess(kHelperExe, L"", CREATE_NO_WINDOW, helper)) return false;
    const uint64_t start = QpcNow();
    while (MsSince(start) < 3000.0) {
        HANDLE map = OpenFileMappingW(FILE_MAP_READ, FALSE, OPENWARP_INPUT_MAP_NAME);
        if (map) {
            const auto* view = static_cast<const OpenWarpInputBuffer*>(MapViewOfFile(map, FILE_MAP_READ, 0, 0, sizeof(OpenWarpInputBuffer)));
            bool alive = false;
            if (view) {
                alive = OpenWarpInputHelperAlive(view, QpcNow());
                UnmapViewOfFile(view);
            }
            CloseHandle(map);
            if (alive) return true;
        }
        SleepMs(50);
    }
    return false;
}

void StopHelper() {
    HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, OPENWARP_HELPER_STOP_EVENT);
    if (ev) {
        SetEvent(ev);
        CloseHandle(ev);
    }
    const uint64_t start = QpcNow();
    while (MsSince(start) < 2000.0) {
        HANDLE map = OpenFileMappingW(FILE_MAP_READ, FALSE, OPENWARP_INPUT_MAP_NAME);
        if (!map) return;
        const auto* view = static_cast<const OpenWarpInputBuffer*>(MapViewOfFile(map, FILE_MAP_READ, 0, 0, sizeof(OpenWarpInputBuffer)));
        bool alive = false;
        if (view) {
            alive = OpenWarpInputHelperAlive(view, QpcNow());
            UnmapViewOfFile(view);
        }
        CloseHandle(map);
        if (!alive) return;
        SleepMs(50);
    }
}

bool WriteConfig(const OpenWarpConfig& wanted) {
    CloseConfig();
    g_configMap = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(OpenWarpConfig), OPENWARP_CONFIG_MAP_NAME);
    if (!g_configMap) return false;
    g_configView = static_cast<OpenWarpConfig*>(MapViewOfFile(g_configMap, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(OpenWarpConfig)));
    if (!g_configView) { CloseConfig(); return false; }
    OpenWarpConfig* view = g_configView;
    const OpenWarpConfig cfg = OpenWarpSanitizeConfig(wanted);
    const uint64_t prev = OpenWarpSeqlockStartWrite(view);
    view->magic = OPENWARP_SHARED_MAGIC;
    view->version = OPENWARP_SHARED_VERSION;
    view->structSize = sizeof(OpenWarpConfig);
    view->headerReserved = 0;
    view->updateCounter = prev + 2;
    view->enabled = cfg.enabled;
    view->toggleHotkeyVK = cfg.toggleHotkeyVK;
    view->frameStartOffsetMs = cfg.frameStartOffsetMs;
    view->mouseSensitivityScaleX = cfg.mouseSensitivityScaleX;
    view->mouseSensitivityScaleY = cfg.mouseSensitivityScaleY;
    view->edgeMode = cfg.edgeMode;
    view->maxShiftPixelsX = cfg.maxShiftPixelsX;
    view->maxShiftPixelsY = cfg.maxShiftPixelsY;
    view->invertY = cfg.invertY;
    view->autoPauseOnCursorVisible = cfg.autoPauseOnCursorVisible;
    view->autoPauseOnFocusLost = cfg.autoPauseOnFocusLost;
    OpenWarpSeqlockEndWrite(view, prev);
    return true;
}

bool InjectDll(HANDLE process, const std::wstring& dllPath) {
    const SIZE_T bytes = (dllPath.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) return false;
    if (!WriteProcessMemory(process, remote, dllPath.c_str(), bytes, nullptr)) {
        VirtualFreeEx(process, remote, 0, MEM_RELEASE);
        return false;
    }
    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto loadLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(k32, "LoadLibraryW"));
    HANDLE th = CreateRemoteThread(process, nullptr, 0, loadLibrary, remote, 0, nullptr);
    if (!th) { VirtualFreeEx(process, remote, 0, MEM_RELEASE); return false; }
    const DWORD wait = WaitForSingleObject(th, 10000);
    const DWORD waitErr = GetLastError();
    DWORD exitCode = 0;
    GetExitCodeThread(th, &exitCode);
    CloseHandle(th);
    VirtualFreeEx(process, remote, 0, MEM_RELEASE);
    wprintf(L"InjectDll: wait=%lu waitErr=%lu threadExit=0x%08lX\n", wait, waitErr, exitCode);
    return wait == WAIT_OBJECT_0 && exitCode != 0;
}

struct TeleReader {
    HANDLE map = nullptr;
    const OpenWarpTelemetry* view = nullptr;
    bool Open() {
        for (int i = 0; i < 200 && !map; ++i) {
            map = OpenFileMappingW(FILE_MAP_READ, FALSE, OPENWARP_TELEMETRY_MAP_NAME);
            if (!map) SleepMs(25);
        }
        if (!map) return false;
        view = static_cast<const OpenWarpTelemetry*>(MapViewOfFile(map, FILE_MAP_READ, 0, 0, sizeof(OpenWarpTelemetry)));
        return view != nullptr;
    }
    bool Read(OpenWarpTelemetry& out) const {
        return view && OpenWarpReadSeqlock(view, &out);
    }
    void Close() {
        if (view) { UnmapViewOfFile(view); view = nullptr; }
        if (map) { CloseHandle(map); map = nullptr; }
    }
    ~TeleReader() { Close(); }
};

template <typename Pred>
bool WaitTelemetry(const TeleReader& reader, int timeoutMs, Pred pred, OpenWarpTelemetry& out, uint64_t minFrameId = 0) {
    out = {};
    const uint64_t start = QpcNow();
    while (MsSince(start) < timeoutMs) {
        OpenWarpTelemetry t{};
        if (reader.Read(t)) {
            if (t.frameId > out.frameId) out = t;
            if (t.frameId >= minFrameId && pred(t)) {
                out = t;
                return true;
            }
        }
        SleepMs(5);
    }
    return false;
}

void SendMouseMove(int dx, int dy) {
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dx = dx;
    in.mi.dy = dy;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &in, sizeof(in));
}

void SendMouseBurst(int dx, int count, int intervalMs = 10) {
    for (int i = 0; i < count; ++i) {
        SendMouseMove(dx, 0);
        SleepMs(intervalMs);
    }
}

void SendKeyTap(WORD vk, int holdMs = 70) {
    INPUT down{};
    down.type = INPUT_KEYBOARD;
    down.ki.wVk = vk;
    INPUT up = down;
    up.ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(1, &down, sizeof(down));
    SleepMs(holdMs);
    SendInput(1, &up, sizeof(up));
}

bool ForceForeground(HWND hwnd) {
    ShowWindow(hwnd, SW_RESTORE);
    ShowWindow(hwnd, SW_SHOW);
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    if (GetForegroundWindow() == hwnd) return true;

    INPUT alt[2]{};
    alt[0].type = INPUT_KEYBOARD;
    alt[0].ki.wVk = VK_MENU;
    alt[1] = alt[0];
    alt[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(1, &alt[0], sizeof(INPUT));
    SetForegroundWindow(hwnd);
    SendInput(1, &alt[1], sizeof(INPUT));
    if (GetForegroundWindow() == hwnd) return true;

    HWND fg = GetForegroundWindow();
    DWORD fgThread = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
    DWORD myThread = GetCurrentThreadId();
    bool attached = false;
    if (fgThread && fgThread != myThread) attached = AttachThreadInput(myThread, fgThread, TRUE) != FALSE;
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);
    if (attached) AttachThreadInput(myThread, fgThread, FALSE);
    return GetForegroundWindow() == hwnd;
}

std::string FlagsToString(uint32_t flags) {
    std::string s;
    auto add = [&](uint32_t bit, const char* name) { if (flags & bit) { if (!s.empty()) s += "|"; s += name; } };
    add(TeleWarpEnabled, "WarpEnabled");
    add(TeleWarpApplied, "WarpApplied");
    add(TeleAutoPausedCursor, "AutoPausedCursor");
    add(TeleCursorVisible, "CursorVisible");
    add(TeleWindowFocused, "Focused");
    add(TeleHdrFormat, "Hdr");
    add(TeleInputHelperAlive, "HelperAlive");
    add(TeleMsaaResolved, "MsaaResolved");
    add(TeleShiftClamped, "ShiftClamped");
    add(TeleRuntimeToggleOff, "RuntimeToggleOff");
    if (s.empty()) s = "0";
    return s;
}

struct Options {
    bool legacy = false;
    int msaa = 1;
    bool skipHotkeys = false;
    bool skipResize = false;
    bool skipHelperRestart = false;
};

} // namespace

int wmain(int argc, wchar_t** argv) {
    Options opts{};
    for (int i = 1; i < argc; ++i) {
        const std::wstring a = argv[i];
        if (a == L"--legacy") opts.legacy = true;
        else if (a == L"--msaa" && i + 1 < argc) opts.msaa = _wtoi(argv[++i]);
        else if (a == L"--skip-hotkeys") opts.skipHotkeys = true;
        else if (a == L"--skip-resize") opts.skipResize = true;
        else if (a == L"--skip-helper-restart") opts.skipHelperRestart = true;
    }
    wprintf(L"=== TestDriver legacy=%d msaa=%d ===\n", opts.legacy ? 1 : 0, opts.msaa);

    HANDLE stdoutHandle = GetStdHandle(STD_OUTPUT_HANDLE);
    (void)stdoutHandle;

    // 1. Config
    OpenWarpConfig cfg = OpenWarpMakeDefaultConfig();
    cfg.mouseSensitivityScaleX = 0.25f;
    cfg.mouseSensitivityScaleY = 0.25f;
    cfg.frameStartOffsetMs = 8.0f;
    cfg.maxShiftPixelsX = 200;
    cfg.maxShiftPixelsY = 150;
    cfg.edgeMode = EdgeClamp;
    cfg.enabled = 1;
    cfg.autoPauseOnCursorVisible = 1;
    cfg.autoPauseOnFocusLost = 1;
    Check(WriteConfig(cfg), "config.write", "");

    // 2. Input helper
    Child helper;
    const bool helperStarted = StartHelper(helper);
    Check(helperStarted, "helper.start", helperStarted ? "" : "InputHelper not alive");

    // 3. TestScene suspended + inject
    Child scene;
    std::wstring args = L"--fps 60 --width 960 --height 540 --frames 3600";
    if (opts.legacy) args += L" --present legacy";
    if (opts.msaa > 1) args += L" --msaa " + std::to_wstring(opts.msaa);
    const bool sceneStarted = StartProcess(kSceneExe, args, CREATE_SUSPENDED, scene);
    Check(sceneStarted, "scene.start", "");
    if (!sceneStarted || !helperStarted) {
        StopHelper();
        return 1;
    }
    const DWORD scenePid = scene.pi.dwProcessId;
    const bool injected = InjectDll(scene.pi.hProcess, kDllPath);
    Check(injected, "inject.LoadLibrary", "");
    ResumeThread(scene.pi.hThread);
    if (!injected) {
        StopProcess(scene);
        StopHelper();
        return 1;
    }

    // 4. Window + telemetry ready
    HWND hwnd = nullptr;
    const uint64_t winStart = QpcNow();
    while (MsSince(winStart) < 8000.0 && !hwnd) {
        hwnd = FindWindowW(L"OpenWarpTestSceneWindow", nullptr);
        if (!hwnd) SleepMs(50);
    }
    Check(hwnd != nullptr, "scene.window", "");
    if (!hwnd) {
        StopProcess(scene);
        StopHelper();
        return 1;
    }

    TeleReader tele;
    Check(tele.Open(), "telemetry.mapping", "");
    OpenWarpTelemetry t{};
    const bool hooked = tele.Open() && WaitTelemetry(tele, 8000, [](const OpenWarpTelemetry& s) {
        return s.hookState == HookHooked && s.frameId > 0;
    }, t);
    {
        char buf[256]{};
        sprintf_s(buf, "hookState=%u frameId=%llu err=%u warn=%u", t.hookState, static_cast<unsigned long long>(t.frameId), t.lastErrorCode, t.lastWarningCode);
        Check(hooked, "telemetry.hooked", buf);
    }
    if (!hooked) {
        StopProcess(scene);
        StopHelper();
        return 1;
    }

    // 5. Focus + cursor hidden
    const bool foreground = ForceForeground(hwnd);
    Check(foreground, "window.foreground", foreground ? "" : "SetForegroundWindow failed");
    // Move cursor to center so injected relative movement has room.
    SetCursorPos(700, 420);
    SleepMs(120);
    OpenWarpTelemetry focusedFrame{};
    const bool focusSeen = WaitTelemetry(tele, 1500, [](const OpenWarpTelemetry& s) {
        return (s.flags & TeleWindowFocused) != 0 && (s.flags & TeleWarpEnabled) != 0 && (s.flags & TeleInputHelperAlive) != 0;
    }, focusedFrame);
    Check(focusSeen, "telemetry.focused+helper", FlagsToString(focusedFrame.flags));
    const bool cursorHidden = WaitTelemetry(tele, 1000, [](const OpenWarpTelemetry& s) {
        return (s.flags & TeleCursorVisible) == 0;
    }, focusedFrame);
    Check(cursorHidden, "cursor.hidden", FlagsToString(focusedFrame.flags));

    // 6. Basic warp applied
    SendMouseBurst(40, 8);
    OpenWarpTelemetry applied{};
    const bool warpApplied = WaitTelemetry(tele, 2000, [](const OpenWarpTelemetry& s) {
        return (s.flags & TeleWarpApplied) != 0 && (s.flags & TeleAutoPausedCursor) == 0 && s.rawMouseDeltaX != 0;
    }, applied);
    {
        char buf[512]{};
        sprintf_s(buf, "frame=%llu rawDx=%d appliedX=%d uvX=%.6f flags=%s pre=%.2fms warp=%.2fms",
            static_cast<unsigned long long>(applied.frameId), applied.rawMouseDeltaX, applied.appliedShiftX,
            applied.uvShiftX, FlagsToString(applied.flags).c_str(), applied.presentPreMs, applied.warpSubmitMs);
        Check(warpApplied, "warp.applied", buf);
    }
    if (warpApplied) {
        const float expectedShiftPx = static_cast<float>(applied.rawMouseDeltaX) * cfg.mouseSensitivityScaleX;
        const bool clamped = (applied.flags & TeleShiftClamped) != 0;
        const bool formulaOk = clamped
            ? std::fabs(applied.appliedShiftX) <= cfg.maxShiftPixelsX
            : (std::fabs(applied.uvShiftX - expectedShiftPx / static_cast<float>(applied.backbufferWidth)) < 2e-5f
               && std::abs(applied.appliedShiftX - static_cast<int32_t>(std::lround(expectedShiftPx))) <= 0);
        char buf[256]{};
        sprintf_s(buf, "rawDx=%d appliedX=%d uvX=%.6f expUv=%.6f clamped=%d width=%u",
            applied.rawMouseDeltaX, applied.appliedShiftX, applied.uvShiftX,
            expectedShiftPx / static_cast<float>(applied.backbufferWidth), clamped ? 1 : 0, applied.backbufferWidth);
        Check(formulaOk, "warp.uv_formula", buf);
        Check(applied.currentProcessId == scenePid, "telemetry.pid", "");
        Check(applied.backbufferWidth == 960 && applied.backbufferHeight == 540, "telemetry.size.initial",
            std::to_string(applied.backbufferWidth) + "x" + std::to_string(applied.backbufferHeight));
        Check(applied.backbufferFormat == DXGI_FORMAT_B8G8R8A8_UNORM, "telemetry.format",
            std::to_string(applied.backbufferFormat));
        Check(applied.apiType == ApiD3D11, "telemetry.api", std::to_string(applied.apiType));
        Check(applied.inputSampleCount > 0 && applied.inputRingWriteCount > 0, "telemetry.input_samples",
            "samples=" + std::to_string(applied.inputSampleCount) + " ring=" + std::to_string(applied.inputRingWriteCount));
        Check(applied.presentPreMs > 0.0f && applied.presentPreMs < 60.0f, "telemetry.present_pre_ms",
            std::to_string(applied.presentPreMs));
        Check(applied.warpSubmitMs >= 0.0f && applied.warpSubmitMs < 20.0f, "telemetry.warp_submit_ms",
            std::to_string(applied.warpSubmitMs));
        if (opts.msaa > 1) {
            Check((applied.flags & TeleMsaaResolved) != 0, "msaa.resolved_flag", FlagsToString(applied.flags));
        } else {
            Check((applied.flags & TeleMsaaResolved) == 0, "non_msaa.no_resolve_flag", FlagsToString(applied.flags));
        }
    }

    // monitor frameId progression
    {
        OpenWarpTelemetry first{};
        tele.Read(first);
        SleepMs(250);
        OpenWarpTelemetry later{};
        const bool advanced = WaitTelemetry(tele, 500, [&](const OpenWarpTelemetry& s) { return s.frameId > first.frameId + 3; }, later);
        Check(advanced, "telemetry.frame_progress",
            "from=" + std::to_string(first.frameId) + " to=" + std::to_string(later.frameId));
    }

    if (!opts.skipHotkeys) {
        // 7. F9 auto-pause visible cursor
        OpenWarpTelemetry beforeF9{};
        tele.Read(beforeF9);
        SendKeyTap(VK_F9);
        OpenWarpTelemetry paused{};
        const bool pausedOk = WaitTelemetry(tele, 1500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleAutoPausedCursor) != 0 && (s.flags & TeleWarpApplied) == 0;
        }, paused, beforeF9.frameId + 1);
        Check(pausedOk, "autopause.cursor_on", FlagsToString(paused.flags));
        SendMouseBurst(35, 4);
        SleepMs(100);
        OpenWarpTelemetry pausedAfterMove{};
        const bool stillPaused = WaitTelemetry(tele, 500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleAutoPausedCursor) != 0 && (s.flags & TeleWarpApplied) == 0;
        }, pausedAfterMove, paused.frameId + 1);
        Check(stillPaused, "autopause.no_warp_while_cursor", FlagsToString(pausedAfterMove.flags));

        // F9 back to hidden => warp again
        OpenWarpTelemetry beforeResume{};
        tele.Read(beforeResume);
        SendKeyTap(VK_F9);
        OpenWarpTelemetry resumed{};
        const bool hiddenAgain = WaitTelemetry(tele, 1500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleAutoPausedCursor) == 0 && (s.flags & TeleCursorVisible) == 0;
        }, resumed, beforeResume.frameId + 1);
        Check(hiddenAgain, "autopause.cursor_off", FlagsToString(resumed.flags));
        SendMouseBurst(40, 6);
        OpenWarpTelemetry warpedAgain{};
        const bool warpResumed = WaitTelemetry(tele, 1500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleWarpApplied) != 0;
        }, warpedAgain, resumed.frameId + 1);
        Check(warpResumed, "autopause.warp_resumes", FlagsToString(warpedAgain.flags));

        // 8. F8 runtime toggle off/on
        OpenWarpTelemetry beforeF8{};
        tele.Read(beforeF8);
        SendKeyTap(VK_F8);
        OpenWarpTelemetry toggledOff{};
        const bool offOk = WaitTelemetry(tele, 1500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleRuntimeToggleOff) != 0 && (s.flags & TeleWarpApplied) == 0;
        }, toggledOff, beforeF8.frameId + 1);
        Check(offOk, "toggle.f8_off", FlagsToString(toggledOff.flags));
        SendMouseBurst(40, 4);
        SleepMs(120);
        OpenWarpTelemetry offAfterMove{};
        const bool staysOff = WaitTelemetry(tele, 500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleRuntimeToggleOff) != 0 && (s.flags & TeleWarpApplied) == 0;
        }, offAfterMove, toggledOff.frameId + 1);
        Check(staysOff, "toggle.no_warp_when_off", FlagsToString(offAfterMove.flags));

        OpenWarpTelemetry beforeF8On{};
        tele.Read(beforeF8On);
        SendKeyTap(VK_F8);
        OpenWarpTelemetry toggledOn{};
        const bool onOk = WaitTelemetry(tele, 1500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleWarpEnabled) != 0 && (s.flags & TeleRuntimeToggleOff) == 0;
        }, toggledOn, beforeF8On.frameId + 1);
        Check(onOk, "toggle.f8_on", FlagsToString(toggledOn.flags));
        OpenWarpTelemetry cursorSettled{};
        const bool settledOk = WaitTelemetry(tele, 1500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleRuntimeToggleOff) == 0 && (s.flags & TeleWarpEnabled) != 0
                && (s.flags & TeleCursorVisible) == 0 && (s.flags & TeleAutoPausedCursor) == 0;
        }, cursorSettled, toggledOn.frameId + 1);
        {
            char dbg[256]{};
            sprintf_s(dbg, "settled=%d frame=%llu flags=%s", settledOk ? 1 : 0,
                static_cast<unsigned long long>(cursorSettled.frameId), FlagsToString(cursorSettled.flags).c_str());
            Check(settledOk, "toggle.cursor_hidden_after_on", dbg);
        }
        SendMouseBurst(40, 6);
        OpenWarpTelemetry warpedAfterOn{};
        const bool warpBack = WaitTelemetry(tele, 1500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleWarpApplied) != 0;
        }, warpedAfterOn, cursorSettled.frameId + 1);
        {
            char dbg[256]{};
            sprintf_s(dbg, "frame=%llu flags=%s rawDx=%d", static_cast<unsigned long long>(warpedAfterOn.frameId),
                FlagsToString(warpedAfterOn.flags).c_str(), warpedAfterOn.rawMouseDeltaX);
            Check(warpBack, "toggle.warp_after_on", dbg);
        }
    }

    if (!opts.skipResize) {
        // 9. ResizeBuffers hook
        RECT rc{};
        GetWindowRect(hwnd, &rc);
        const int outerW = rc.right - rc.left;
        const int outerH = rc.bottom - rc.top;
        const int targetOuterW = outerW + 137;
        const int targetOuterH = outerH + 73;
        SetWindowPos(hwnd, nullptr, 0, 0, targetOuterW, targetOuterH, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        const uint32_t oldW = applied.backbufferWidth;
        const uint32_t oldH = applied.backbufferHeight;
        OpenWarpTelemetry resized{};
        const bool resizedOk = WaitTelemetry(tele, 2500, [&](const OpenWarpTelemetry& s) {
            return s.backbufferWidth != oldW || s.backbufferHeight != oldH;
        }, resized);
        char buf[256]{};
        sprintf_s(buf, "old=%ux%u new=%ux%u err=%u warn=%u", oldW, oldH, resized.backbufferWidth, resized.backbufferHeight, resized.lastErrorCode, resized.lastWarningCode);
        Check(resizedOk, "resize.backbuffer_changed", buf);
        if (resizedOk) {
            ForceForeground(hwnd);
            SleepMs(100);
            SendMouseBurst(40, 8);
            OpenWarpTelemetry afterResizeWarp{};
            const bool warpAfterResize = WaitTelemetry(tele, 2000, [](const OpenWarpTelemetry& s) {
                return (s.flags & TeleWarpApplied) != 0 && s.backbufferWidth != 0;
            }, afterResizeWarp, resized.frameId + 1);
            char buf2[384]{};
            sprintf_s(buf2, "frame=%llu size=%ux%u flags=%s err=%u", static_cast<unsigned long long>(afterResizeWarp.frameId),
                afterResizeWarp.backbufferWidth, afterResizeWarp.backbufferHeight, FlagsToString(afterResizeWarp.flags).c_str(), afterResizeWarp.lastErrorCode);
            Check(warpAfterResize, "resize.warp_still_works", buf2);
        }
    }

    if (!opts.skipHelperRestart) {
        // 10. Helper stop => warning/no warp; helper restart => reopen mapping and warp again.
        OpenWarpTelemetry beforeStop{};
        tele.Read(beforeStop);
        StopHelper();
        OpenWarpTelemetry helperGone{};
        const bool goneOk = WaitTelemetry(tele, 2500, [](const OpenWarpTelemetry& s) {
            return (s.flags & TeleInputHelperAlive) == 0 && (s.flags & TeleWarpApplied) == 0 && s.lastWarningCode == WarnInputHelperMissing;
        }, helperGone, beforeStop.frameId + 1);
        Check(goneOk, "helper.stopped_detected", FlagsToString(helperGone.flags) + " warn=" + std::to_string(helperGone.lastWarningCode));

        Child helper2;
        const bool restarted = StartHelper(helper2);
        Check(restarted, "helper.restarted", "");
        if (restarted) {
            // Wait through the 500 ms retry interval and keep sending movement until warp applies.
            const uint64_t start = QpcNow();
            bool recovered = false;
            OpenWarpTelemetry afterRecover{};
            while (MsSince(start) < 4000.0 && !recovered) {
                SendMouseBurst(40, 3, 12);
                recovered = WaitTelemetry(tele, 300, [](const OpenWarpTelemetry& s) {
                    return (s.flags & TeleInputHelperAlive) != 0 && (s.flags & TeleWarpApplied) != 0;
                }, afterRecover, helperGone.frameId + 1);
            }
            Check(recovered, "helper.recovered_warp", FlagsToString(afterRecover.flags) + " warn=" + std::to_string(afterRecover.lastWarningCode));
            StopProcess(helper2);
        }
    }

    // Cleanup
    CloseConfig();
    tele.Close();
    if (IsWindow(hwnd)) PostMessageW(hwnd, WM_CLOSE, 0, 0);
    if (WaitForSingleObject(scene.pi.hProcess, 3000) != WAIT_OBJECT_0) {
        TerminateProcess(scene.pi.hProcess, 1);
    }
    scene.Close();
    StopHelper();
    if (helper.valid) {
        if (WaitForSingleObject(helper.pi.hProcess, 2000) != WAIT_OBJECT_0) TerminateProcess(helper.pi.hProcess, 0);
        helper.Close();
    }
    wprintf(L"=== TestDriver done failures=%d ===\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
