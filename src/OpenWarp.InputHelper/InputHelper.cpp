// OpenWarp.InputHelper - external Raw Input ring-buffer daemon.
// Runs a hidden top-level window + message loop on a dedicated THREAD_PRIORITY_TIME_CRITICAL thread,
// registers mouse input with RIDEV_INPUTSINK and publishes QPC-timestamped samples to
// Local\OpenWarp.Input.v1. No game process registers Raw Input itself.

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <atomic>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

#include "OpenWarpShared.h"

using namespace OpenWarp;

namespace {

constexpr wchar_t kWindowClass[] = L"OpenWarpInputHelperSinkWindow";
constexpr UINT_PTR kHeartbeatTimerId = 1;
constexpr UINT kHeartbeatIntervalMs = 50;

HANDLE g_stopEvent = nullptr;
HANDLE g_mapping = nullptr;
OpenWarpInputBuffer* g_buffer = nullptr;
std::atomic<bool> g_sinkRunning{false};
std::atomic<bool> g_absoluteSkipLogged{false};
HWND g_hwnd = nullptr;
LARGE_INTEGER g_qpcFreq{};
uint64_t g_localWriteCount = 0;

std::string JsonEscape(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (char ch : in) {
        switch (ch) {
        case '\\': out += "\\\\"; break;
        case '"': out += "\\\""; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (static_cast<unsigned char>(ch) < 0x20) out += ' ';
            else out += ch;
            break;
        }
    }
    return out;
}

std::wstring LogPathForToday() {
    SYSTEMTIME st{};
    GetSystemTime(&st);
    wchar_t name[64]{};
    swprintf_s(name, L"inputhelper-%04u%02u%02u.jsonl", st.wYear, st.wMonth, st.wDay);
    return std::wstring(OPENWARP_TEMP_LOG_DIR) + L"\\" + name;
}

void LogLine(const char* level, const char* action, const std::string& message) {
    SYSTEMTIME st{};
    GetSystemTime(&st);
    char ts[40]{};
    sprintf_s(ts, "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    std::string line = "{\"timestamp\":\"";
    line += ts;
    line += "\",\"source\":\"OpenWarp.InputHelper\",\"level\":\"";
    line += level;
    line += "\",\"action\":\"";
    line += action;
    line += "\",\"message\":\"";
    line += JsonEscape(message);
    line += "\"}\n";

    const std::wstring path = LogPathForToday();
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(h, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
        CloseHandle(h);
    }
}

void EnsureTempDirectories() {
    std::error_code ec;
    std::filesystem::create_directories(OPENWARP_TEMP_DIR, ec);
    std::filesystem::create_directories(OPENWARP_TEMP_BUILD_DIR, ec);
    std::filesystem::create_directories(OPENWARP_TEMP_SHADER_DIR, ec);
    std::filesystem::create_directories(OPENWARP_TEMP_LOG_DIR, ec);
    std::filesystem::create_directories(OPENWARP_TEMP_SUBPROC_DIR, ec);
}

bool InitInputMapping(std::string& errorText) {
    g_mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(OpenWarpInputBuffer), OPENWARP_INPUT_MAP_NAME);
    if (!g_mapping) {
        errorText = "CreateFileMappingW failed: " + std::to_string(GetLastError());
        return false;
    }
    g_buffer = static_cast<OpenWarpInputBuffer*>(MapViewOfFile(g_mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(OpenWarpInputBuffer)));
    if (!g_buffer) {
        errorText = "MapViewOfFile failed: " + std::to_string(GetLastError());
        CloseHandle(g_mapping);
        g_mapping = nullptr;
        return false;
    }

    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    g_qpcFreq = freq;

    std::memset(g_buffer, 0, sizeof(OpenWarpInputBuffer));
    g_buffer->version = OPENWARP_SHARED_VERSION;
    g_buffer->structSize = sizeof(OpenWarpInputBuffer);
    g_buffer->capacity = OPENWARP_INPUT_CAPACITY;
    g_buffer->status = InputStopped;
    g_buffer->qpcFrequency = static_cast<uint64_t>(freq.QuadPart);
    g_buffer->reserved0 = 0;

    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    std::atomic_ref<uint64_t>(g_buffer->writeCount).store(0, std::memory_order_release);
    std::atomic_ref<uint64_t>(g_buffer->heartbeatTimestamp).store(static_cast<uint64_t>(now.QuadPart), std::memory_order_release);
    g_buffer->status = InputRunning;
    // Publish magic last so consumers never observe a half-initialized header.
    std::atomic_thread_fence(std::memory_order_release);
    g_buffer->magic = OPENWARP_SHARED_MAGIC;
    return true;
}

void CloseInputMapping() {
    if (g_buffer) {
        g_buffer->status = InputStopped;
        std::atomic_thread_fence(std::memory_order_release);
        UnmapViewOfFile(g_buffer);
        g_buffer = nullptr;
    }
    if (g_mapping) {
        CloseHandle(g_mapping);
        g_mapping = nullptr;
    }
}

void UpdateHeartbeat() {
    if (!g_buffer) return;
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    std::atomic_ref<uint64_t>(g_buffer->heartbeatTimestamp).store(static_cast<uint64_t>(now.QuadPart), std::memory_order_release);
}

void PublishSample(int32_t dx, int32_t dy, uint64_t timestampQpc) {
    if (!g_buffer) return;
    const uint64_t seq = g_localWriteCount + 1;
    g_localWriteCount = seq;
    OpenWarpInputEntry& slot = g_buffer->entries[seq % OPENWARP_INPUT_CAPACITY];
    auto seqRef = std::atomic_ref<uint64_t>(slot.seq);

    // Per-entry seqlock: invalidate slot, write payload, publish seq, then publish ring head.
    seqRef.store(0, std::memory_order_release);
    std::atomic_thread_fence(std::memory_order_release);
    slot.timestamp = timestampQpc;
    slot.dx = dx;
    slot.dy = dy;
    slot.flags = InputFlagNone;
    slot.reserved = 0;
    std::atomic_thread_fence(std::memory_order_release);
    seqRef.store(seq, std::memory_order_release);
    std::atomic_ref<uint64_t>(g_buffer->writeCount).store(seq, std::memory_order_release);

    g_buffer->lastSampleTimestamp = timestampQpc;
    g_buffer->lastSampleDx = dx;
    g_buffer->lastSampleDy = dy;
}

void HandleRawInput(LPARAM lParam) {
    // Timestamp first: before parsing the raw input packet.
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    const uint64_t timestamp = static_cast<uint64_t>(now.QuadPart);

    UINT size = 0;
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER)) != 0 || size == 0) {
        return;
    }
    alignas(8) BYTE stackBuffer[sizeof(RAWINPUT) + 64]{};
    std::vector<BYTE> heapBuffer;
    BYTE* data = stackBuffer;
    if (size > sizeof(stackBuffer)) {
        heapBuffer.resize(size);
        data = heapBuffer.data();
    }
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, data, &size, sizeof(RAWINPUTHEADER)) != size) {
        return;
    }
    const RAWINPUT* raw = reinterpret_cast<const RAWINPUT*>(data);
    if (raw->header.dwType != RIM_TYPEMOUSE) return;

    const RAWMOUSE& mouse = raw->data.mouse;
    if ((mouse.usFlags & MOUSE_MOVE_ABSOLUTE) != 0) {
        // Absolute devices (RDP/tablet) are not usable as relative counts; skip them.
        if (!g_absoluteSkipLogged.exchange(true, std::memory_order_relaxed)) {
            LogLine("warning", "input.absoluteSkipped", "Absolute mouse device detected; sample skipped. Relative mouse required.");
        }
        return;
    }
    const int32_t dx = static_cast<int32_t>(mouse.lLastX);
    const int32_t dy = static_cast<int32_t>(mouse.lLastY);
    if (dx == 0 && dy == 0) return; // button-only packet without movement
    PublishSample(dx, dy, timestamp);
}

LRESULT CALLBACK SinkWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_INPUT:
        HandleRawInput(lParam);
        return 0;
    case WM_TIMER:
        if (wParam == kHeartbeatTimerId) UpdateHeartbeat();
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

bool InitSinkWindow(std::string& errorText) {
    HINSTANCE hinst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = SinkWndProc;
    wc.hInstance = hinst;
    wc.lpszClassName = kWindowClass;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        errorText = "RegisterClassExW failed: " + std::to_string(GetLastError());
        return false;
    }
    g_hwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW, kWindowClass, L"OpenWarp InputHelper Sink", WS_POPUP,
        0, 0, 0, 0, nullptr, nullptr, hinst, nullptr);
    if (!g_hwnd) {
        errorText = "CreateWindowExW failed: " + std::to_string(GetLastError());
        return false;
    }

    RAWINPUTDEVICE rid{};
    rid.usUsagePage = 0x01; // Generic desktop controls
    rid.usUsage = 0x02;     // Mouse
    rid.dwFlags = RIDEV_INPUTSINK;
    rid.hwndTarget = g_hwnd;
    if (!RegisterRawInputDevices(&rid, 1, sizeof(rid))) {
        errorText = "RegisterRawInputDevices(RIDEV_INPUTSINK) failed: " + std::to_string(GetLastError());
        DestroyWindow(g_hwnd);
        g_hwnd = nullptr;
        return false;
    }
    SetTimer(g_hwnd, kHeartbeatTimerId, kHeartbeatIntervalMs, nullptr);
    return true;
}

void ShutdownSinkWindow() {
    if (g_hwnd) {
        KillTimer(g_hwnd, kHeartbeatTimerId);
        RAWINPUTDEVICE rid{};
        rid.usUsagePage = 0x01;
        rid.usUsage = 0x02;
        rid.dwFlags = RIDEV_REMOVE;
        rid.hwndTarget = nullptr;
        RegisterRawInputDevices(&rid, 1, sizeof(rid));
        DestroyWindow(g_hwnd);
        g_hwnd = nullptr;
    }
}

struct SinkInitResult {
    HANDLE initDone = nullptr;
    bool ok = false;
    std::string error;
};

DWORD WINAPI SinkThreadProc(LPVOID param) {
    auto* init = static_cast<SinkInitResult*>(param);
    // Dedicated time-critical thread owns the raw input sink and its message loop.
    if (!SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL)) {
        LogLine("warning", "thread.priority", "SetThreadPriority(THREAD_PRIORITY_TIME_CRITICAL) failed: " + std::to_string(GetLastError()));
    }

    std::string error;
    if (!InitSinkWindow(error)) {
        init->ok = false;
        init->error = error;
        SetEvent(init->initDone);
        return 1;
    }

    init->ok = true;
    SetEvent(init->initDone);
    g_sinkRunning.store(true, std::memory_order_release);

    MSG msg{};
    bool quit = false;
    while (!quit) {
        const DWORD wait = MsgWaitForMultipleObjects(1, &g_stopEvent, FALSE, 50, QS_ALLINPUT);
        if (wait == WAIT_OBJECT_0) break;
        if (wait == WAIT_FAILED) break;

        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                quit = true;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    g_sinkRunning.store(false, std::memory_order_release);
    ShutdownSinkWindow();
    if (g_buffer) {
        std::atomic_ref<uint64_t>(g_buffer->heartbeatTimestamp).store(0, std::memory_order_release);
    }
    return 0;
}

int PrintStatus() {
    HANDLE mapping = OpenFileMappingW(FILE_MAP_READ, FALSE, OPENWARP_INPUT_MAP_NAME);
    if (!mapping) {
        wprintf(L"InputHelper: not running (mapping not found, error %lu)\n", GetLastError());
        return 1;
    }
    const auto* buf = static_cast<const OpenWarpInputBuffer*>(MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, sizeof(OpenWarpInputBuffer)));
    if (!buf) {
        wprintf(L"InputHelper: MapViewOfFile failed (%lu)\n", GetLastError());
        CloseHandle(mapping);
        return 1;
    }
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    const uint64_t nowQpc = static_cast<uint64_t>(now.QuadPart);
    const bool headerOk = OpenWarpInputHeaderValid(buf);
    const bool alive = OpenWarpInputHelperAlive(buf, nowQpc);
    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    double heartbeatAgeMs = -1.0;
    if (headerOk && buf->heartbeatTimestamp > 0 && nowQpc >= buf->heartbeatTimestamp) {
        heartbeatAgeMs = static_cast<double>(nowQpc - buf->heartbeatTimestamp) * 1000.0 / static_cast<double>(freq.QuadPart);
    }
    wprintf(L"InputHelper: header=%s alive=%s status=%u magic=0x%08X version=%u size=%u capacity=%u\n",
        headerOk ? L"ok" : L"INVALID", alive ? L"yes" : L"no",
        buf->status, buf->magic, buf->version, buf->structSize, buf->capacity);
    wprintf(L"  writeCount=%llu heartbeatAgeMs=%.1f lastSampleTimestamp=%llu lastDx=%d lastDy=%d\n",
        static_cast<unsigned long long>(buf->writeCount), heartbeatAgeMs,
        static_cast<unsigned long long>(buf->lastSampleTimestamp), buf->lastSampleDx, buf->lastSampleDy);
    UnmapViewOfFile(buf);
    CloseHandle(mapping);
    return alive ? 0 : 1;
}

int SignalStop() {
    HANDLE ev = OpenEventW(EVENT_MODIFY_STATE, FALSE, OPENWARP_HELPER_STOP_EVENT);
    if (!ev) {
        wprintf(L"InputHelper: no running instance (stop event not found, error %lu)\n", GetLastError());
        return 1;
    }
    SetEvent(ev);
    CloseHandle(ev);
    wprintf(L"InputHelper: stop signaled\n");
    return 0;
}

BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType) {
    if (g_stopEvent) SetEvent(g_stopEvent);
    if (ctrlType == CTRL_CLOSE_EVENT || ctrlType == CTRL_LOGOFF_EVENT || ctrlType == CTRL_SHUTDOWN_EVENT) {
        return FALSE; // let the OS terminate after giving us a brief chance
    }
    return TRUE;
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    EnsureTempDirectories();

    bool doStop = false;
    bool doStatus = false;
    int maxSeconds = 0;
    for (int i = 1; i < argc; ++i) {
        if (wcscmp(argv[i], L"--stop") == 0) doStop = true;
        else if (wcscmp(argv[i], L"--status") == 0) doStatus = true;
        else if (wcscmp(argv[i], L"--max-seconds") == 0 && i + 1 < argc) {
            maxSeconds = _wtoi(argv[++i]);
            if (maxSeconds < 0) maxSeconds = 0;
        } else if (wcscmp(argv[i], L"--help") == 0 || wcscmp(argv[i], L"-h") == 0) {
            wprintf(L"OpenWarp.InputHelper [--status] [--stop] [--max-seconds N]\n");
            return 0;
        }
    }
    if (doStop) return SignalStop();
    if (doStatus) return PrintStatus();

    HANDLE mutex = CreateMutexW(nullptr, TRUE, OPENWARP_HELPER_MUTEX);
    if (!mutex) {
        fwprintf(stderr, L"InputHelper: CreateMutexW failed (%lu)\n", GetLastError());
        return 1;
    }
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        fwprintf(stderr, L"InputHelper: already running (singleton mutex exists)\n");
        CloseHandle(mutex);
        return 2;
    }

    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, OPENWARP_HELPER_STOP_EVENT);
    if (!g_stopEvent) {
        fwprintf(stderr, L"InputHelper: CreateEventW failed (%lu)\n", GetLastError());
        ReleaseMutex(mutex);
        CloseHandle(mutex);
        return 1;
    }
    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);

    std::string error;
    if (!InitInputMapping(error)) {
        fwprintf(stderr, L"InputHelper: shared memory init failed: %hs\n", error.c_str());
        LogLine("error", "input.init", error);
        CloseHandle(g_stopEvent);
        ReleaseMutex(mutex);
        CloseHandle(mutex);
        return 1;
    }

    SinkInitResult init{};
    init.initDone = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE sinkThread = CreateThread(nullptr, 0, SinkThreadProc, &init, 0, nullptr);
    if (!sinkThread || !init.initDone) {
        fwprintf(stderr, L"InputHelper: failed to create sink thread (%lu)\n", GetLastError());
        CloseInputMapping();
        CloseHandle(g_stopEvent);
        ReleaseMutex(mutex);
        CloseHandle(mutex);
        return 1;
    }
    WaitForSingleObject(init.initDone, 5000);
    CloseHandle(init.initDone);
    if (!init.ok) {
        fwprintf(stderr, L"InputHelper: raw input sink init failed: %hs\n", init.error.c_str());
        LogLine("error", "input.register", init.error);
        g_buffer->status = InputError;
        g_buffer->lastErrorCode = ErrInputRegister;
        WaitForSingleObject(sinkThread, 2000);
        CloseHandle(sinkThread);
        CloseInputMapping();
        CloseHandle(g_stopEvent);
        ReleaseMutex(mutex);
        CloseHandle(mutex);
        return 1;
    }

    LogLine("info", "helper.start", "Raw Input sink running on THREAD_PRIORITY_TIME_CRITICAL thread");
    wprintf(L"OpenWarp.InputHelper running (RIDEV_INPUTSINK, THREAD_PRIORITY_TIME_CRITICAL). Ctrl+C or --stop to exit.\n");

    const ULONGLONG startTick = GetTickCount64();
    while (true) {
        const DWORD wait = WaitForSingleObject(g_stopEvent, 100);
        if (wait == WAIT_OBJECT_0) break;
        if (WaitForSingleObject(sinkThread, 0) == WAIT_OBJECT_0) break;
        if (maxSeconds > 0 && (GetTickCount64() - startTick) >= static_cast<ULONGLONG>(maxSeconds) * 1000ULL) {
            SetEvent(g_stopEvent);
            break;
        }
    }

    SetEvent(g_stopEvent);
    WaitForSingleObject(sinkThread, 3000);
    CloseHandle(sinkThread);
    LogLine("info", "helper.stop", "Raw Input helper stopped");
    CloseInputMapping();
    CloseHandle(g_stopEvent);
    g_stopEvent = nullptr;
    ReleaseMutex(mutex);
    CloseHandle(mutex);
    return 0;
}
