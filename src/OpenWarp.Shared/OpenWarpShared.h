#pragma once

// OpenWarp.Shared - binary layout and lock-free helpers for all OpenWarp processes.
// Rules:
//   - Only uint32/int32/float/uint64 fields, natural alignment, no Pack=1, no bool.
//   - Every size/offset is checked with static_assert below and at VB startup.
//   - Shared memory contains no pointers or handles.

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

#define OPENWARP_SHARED_MAGIC       0x4F575052u  // 'OWPR'
#define OPENWARP_SHARED_VERSION     2u
#define OPENWARP_INPUT_CAPACITY     2048u

#define OPENWARP_TEMP_DIR           L"G:\\KI Projekte\\Local Projekt\\OpenWarp Late-Warp\\temp"
#define OPENWARP_TEMP_BUILD_DIR     L"G:\\KI Projekte\\Local Projekt\\OpenWarp Late-Warp\\temp\\build"
#define OPENWARP_TEMP_SHADER_DIR    L"G:\\KI Projekte\\Local Projekt\\OpenWarp Late-Warp\\temp\\shaders"
#define OPENWARP_TEMP_LOG_DIR       L"G:\\KI Projekte\\Local Projekt\\OpenWarp Late-Warp\\temp\\logs"
#define OPENWARP_TEMP_SUBPROC_DIR   L"G:\\KI Projekte\\Local Projekt\\OpenWarp Late-Warp\\temp\\tmp"

#define OPENWARP_CONFIG_MAP_NAME    L"Local\\OpenWarp.Config.v1"
#define OPENWARP_TELEMETRY_MAP_NAME L"Local\\OpenWarp.Telemetry.v1"
#define OPENWARP_INPUT_MAP_NAME     L"Local\\OpenWarp.Input.v1"
#define OPENWARP_HELPER_STOP_EVENT  L"Local\\OpenWarp.InputHelper.Stop"
#define OPENWARP_HELPER_MUTEX       L"Local\\OpenWarp.InputHelper.Singleton"

namespace OpenWarp {

// ---------------------------------------------------------------------------
// Enums (stored as uint32 in shared memory)
// ---------------------------------------------------------------------------

enum EdgeMode : uint32_t {
    EdgeClamp = 0,
    EdgeMirror = 1,
    EdgeFadeToBlack = 2,
};

enum ApiType : uint32_t {
    ApiUnknown = 0,
    ApiD3D11 = 1,
    ApiVulkan = 2,
};

enum HookState : uint32_t {
    HookNotLoaded = 0,
    HookInitializing = 1,
    HookWaitForGraphics = 2,
    HookHooked = 3,
    HookDisabled = 4,
    HookError = 5,
};

enum InputHelperStatus : uint32_t {
    InputStopped = 0,
    InputRunning = 1,
    InputError = 2,
};

enum InputSampleFlags : uint32_t {
    InputFlagNone = 0,
    InputFlagSynthetic = 1u << 0,
};

enum TelemetryFlags : uint32_t {
    TeleWarpEnabled         = 1u << 0,
    TeleWarpApplied         = 1u << 1,
    TeleAutoPausedCursor    = 1u << 2,
    TeleCursorVisible       = 1u << 3,
    TeleWindowFocused       = 1u << 4,
    TeleHdrFormat           = 1u << 5,
    TeleInputHelperAlive    = 1u << 6,
    TeleMsaaResolved        = 1u << 7,
    TeleShiftClamped        = 1u << 8,
    TeleRuntimeToggleOff    = 1u << 9,
};

// Numeric error codes. UI maps them to German text; no strings live in shared memory.
enum ErrorCode : uint32_t {
    ErrNone = 0,
    ErrSharedMemoryOpen = 1,
    ErrSharedMemoryLayout = 2,
    ErrMinHookInit = 3,
    ErrMinHookCreate = 4,
    ErrMinHookEnable = 5,
    ErrDummyDevice = 6,
    ErrD3D11DeviceNull = 7,
    ErrBackbufferGet = 8,
    ErrCopyTextureCreate = 9,
    ErrCopySrvCreate = 10,
    ErrBackbufferRtvCreate = 11,
    ErrShaderCompile = 12,
    ErrPipelineCreate = 13,
    ErrConstantBufferCreate = 14,
    ErrWarpDraw = 15,
    ErrUnsupportedBackbufferFormat = 16,
    ErrInputMapOpen = 17,
    ErrInputRegister = 18,
    ErrInputWindow = 19,
    ErrDxgiLoad = 20,
};

// Warnings are non-fatal conditions; warp may still be active or safely skipped.
enum WarningCode : uint32_t {
    WarnNone = 0,
    WarnInputHelperMissing = 1,
    WarnUnsupportedBackbufferFormat = 2,
    WarnResizeBuffersHookMissing = 3,
    WarnPresent1Unavailable = 4,
    WarnInputAbsoluteDeviceSkipped = 5,
    WarnHookPartial = 6,
};

// ---------------------------------------------------------------------------
// Shared structures
// ---------------------------------------------------------------------------

// UI -> hook. Size 128.
struct alignas(8) OpenWarpConfig {
    uint32_t magic;                       // 0
    uint32_t version;                     // 4
    uint32_t structSize;                  // 8
    uint32_t headerReserved;              // 12
    uint64_t seq;                         // 16  even = stable, odd = writer active
    uint64_t updateCounter;               // 24
    uint32_t enabled;                     // 32
    uint32_t toggleHotkeyVK;              // 36
    float    frameStartOffsetMs;          // 40
    float    mouseSensitivityScaleX;      // 44
    float    mouseSensitivityScaleY;      // 48
    uint32_t edgeMode;                    // 52
    int32_t  maxShiftPixelsX;             // 56
    int32_t  maxShiftPixelsY;             // 60
    uint32_t invertY;                     // 64
    uint32_t autoPauseOnCursorVisible;    // 68
    uint32_t autoPauseOnFocusLost;        // 72
    uint32_t reserved0;                   // 76
    uint32_t reserved1;                   // 80
    uint32_t reserved2;                   // 84
    uint32_t reserved3;                   // 88
    uint32_t reserved4;                   // 92
    uint32_t reserved5;                   // 96
    uint32_t reserved6;                   // 100
    uint32_t reserved7;                   // 104
    uint32_t reserved8;                   // 108
    uint32_t reserved9;                   // 112
    uint32_t reserved10;                  // 116
    uint32_t reserved11;                  // 120
    uint32_t reserved12;                  // 124
};

// Hook -> UI. Size 160. UI skips updates while frameId is unchanged.
struct alignas(8) OpenWarpTelemetry {
    uint32_t magic;                       // 0
    uint32_t version;                     // 4
    uint32_t structSize;                  // 8
    uint32_t headerReserved;              // 12
    uint64_t seq;                         // 16
    uint64_t frameId;                     // 24
    int32_t  rawMouseDeltaX;              // 32
    int32_t  rawMouseDeltaY;              // 36
    int32_t  appliedShiftX;               // 40  rounded pixels; +X samples right => image moves left
    int32_t  appliedShiftY;               // 44
    float    uvShiftX;                    // 48  (dx_counts * scaleX) / width
    float    uvShiftY;                    // 52
    float    frameStartOffsetMs;          // 56
    float    frameTimeMs;                 // 60
    float    presentIntervalMs;           // 64
    float    presentPreMs;                // 68  t_present_pre - t_frame_start_estimate
    float    warpSubmitMs;                // 72  CPU time in hook (copy/draw submit), not GPU time
    float    inputSampleAgeMs;            // 76  age of newest helper sample at present entry
    uint32_t inputSampleCount;            // 80
    uint32_t flags;                       // 84  TelemetryFlags
    uint32_t hookState;                   // 88  HookState
    uint32_t apiType;                     // 92  ApiType
    uint32_t currentProcessId;            // 96
    uint32_t backbufferWidth;             // 100
    uint32_t backbufferHeight;            // 104
    uint32_t backbufferFormat;            // 108 DXGI_FORMAT / VkFormat numeric
    uint32_t lastErrorCode;               // 112 ErrorCode
    uint32_t lastWarningCode;             // 116 WarningCode
    uint64_t inputRingWriteCount;         // 120 snapshot used for this frame
    uint64_t lastInputTimestamp;          // 128 QPC of newest helper sample
    uint64_t reserved0;                   // 136
    uint64_t reserved1;                   // 144
    uint64_t reserved2;                   // 152
};

// One raw-input sample. Natural alignment; seqlock is per entry (seq == 0 means writing).
struct alignas(8) OpenWarpInputEntry {
    uint64_t seq;                         // 0  1-based sample sequence, 0 invalid/in-progress
    uint64_t timestamp;                   // 8  QPC at WM_INPUT receipt
    int32_t  dx;                          // 16 raw relative mouse counts
    int32_t  dy;                          // 20
    uint32_t flags;                       // 24 InputSampleFlags
    uint32_t reserved;                    // 28
};

// InputHelper -> consumers. Size 65616.
struct alignas(8) OpenWarpInputBuffer {
    uint32_t magic;                       // 0
    uint32_t version;                     // 4
    uint32_t structSize;                  // 8
    uint32_t capacity;                    // 12
    uint32_t status;                      // 16 InputHelperStatus
    uint32_t lastErrorCode;               // 20 ErrorCode
    uint64_t qpcFrequency;                // 24
    uint64_t writeCount;                  // 32  latest published 1-based sample sequence
    uint64_t heartbeatTimestamp;          // 40  QPC, updated while helper runs
    uint64_t lastSampleTimestamp;         // 48  latest sample QPC (diagnostics)
    int32_t  lastSampleDx;                // 56
    int32_t  lastSampleDy;                // 60
    uint32_t flags;                       // 64
    uint32_t headerReserved;              // 68
    uint64_t reserved0;                   // 72
    OpenWarpInputEntry entries[OPENWARP_INPUT_CAPACITY]; // 80
};

// ---------------------------------------------------------------------------
// Layout assertions (must match OpenWarpShared.vb)
// ---------------------------------------------------------------------------

#define OPENWARP_OFFSET(T, F) offsetof(T, F)

static_assert(sizeof(OpenWarpConfig) == 128, "OpenWarpConfig size");
static_assert(alignof(OpenWarpConfig) == 8, "OpenWarpConfig align");
static_assert(OPENWARP_OFFSET(OpenWarpConfig, magic) == 0);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, version) == 4);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, structSize) == 8);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, headerReserved) == 12);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, seq) == 16);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, updateCounter) == 24);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, enabled) == 32);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, toggleHotkeyVK) == 36);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, frameStartOffsetMs) == 40);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, mouseSensitivityScaleX) == 44);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, mouseSensitivityScaleY) == 48);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, edgeMode) == 52);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, maxShiftPixelsX) == 56);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, maxShiftPixelsY) == 60);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, invertY) == 64);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, autoPauseOnCursorVisible) == 68);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, autoPauseOnFocusLost) == 72);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, reserved0) == 76);
static_assert(OPENWARP_OFFSET(OpenWarpConfig, reserved12) == 124);

static_assert(sizeof(OpenWarpTelemetry) == 160, "OpenWarpTelemetry size");
static_assert(alignof(OpenWarpTelemetry) == 8, "OpenWarpTelemetry align");
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, magic) == 0);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, version) == 4);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, structSize) == 8);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, headerReserved) == 12);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, seq) == 16);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, frameId) == 24);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, rawMouseDeltaX) == 32);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, rawMouseDeltaY) == 36);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, appliedShiftX) == 40);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, appliedShiftY) == 44);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, uvShiftX) == 48);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, uvShiftY) == 52);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, frameStartOffsetMs) == 56);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, frameTimeMs) == 60);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, presentIntervalMs) == 64);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, presentPreMs) == 68);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, warpSubmitMs) == 72);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, inputSampleAgeMs) == 76);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, inputSampleCount) == 80);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, flags) == 84);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, hookState) == 88);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, apiType) == 92);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, currentProcessId) == 96);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, backbufferWidth) == 100);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, backbufferHeight) == 104);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, backbufferFormat) == 108);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, lastErrorCode) == 112);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, lastWarningCode) == 116);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, inputRingWriteCount) == 120);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, lastInputTimestamp) == 128);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, reserved0) == 136);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, reserved1) == 144);
static_assert(OPENWARP_OFFSET(OpenWarpTelemetry, reserved2) == 152);

static_assert(sizeof(OpenWarpInputEntry) == 32, "OpenWarpInputEntry size");
static_assert(OPENWARP_OFFSET(OpenWarpInputEntry, seq) == 0);
static_assert(OPENWARP_OFFSET(OpenWarpInputEntry, timestamp) == 8);
static_assert(OPENWARP_OFFSET(OpenWarpInputEntry, dx) == 16);
static_assert(OPENWARP_OFFSET(OpenWarpInputEntry, dy) == 20);
static_assert(OPENWARP_OFFSET(OpenWarpInputEntry, flags) == 24);
static_assert(OPENWARP_OFFSET(OpenWarpInputEntry, reserved) == 28);

static_assert(sizeof(OpenWarpInputBuffer) == 65616, "OpenWarpInputBuffer size");
static_assert(alignof(OpenWarpInputBuffer) == 8, "OpenWarpInputBuffer align");
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, magic) == 0);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, version) == 4);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, structSize) == 8);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, capacity) == 12);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, status) == 16);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, qpcFrequency) == 24);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, writeCount) == 32);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, heartbeatTimestamp) == 40);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, lastSampleTimestamp) == 48);
static_assert(OPENWARP_OFFSET(OpenWarpInputBuffer, entries) == 80);

#undef OPENWARP_OFFSET

static_assert(std::is_trivially_copyable_v<OpenWarpConfig>);
static_assert(std::is_trivially_copyable_v<OpenWarpTelemetry>);
static_assert(std::is_trivially_copyable_v<OpenWarpInputBuffer>);

// ---------------------------------------------------------------------------
// Defaults and helpers
// ---------------------------------------------------------------------------

inline bool OpenWarpValidateHeader(uint32_t magic, uint32_t version, uint32_t structSize, uint32_t expectedSize) noexcept {
    return magic == OPENWARP_SHARED_MAGIC && version == OPENWARP_SHARED_VERSION && structSize == expectedSize;
}

inline OpenWarpConfig OpenWarpMakeDefaultConfig() noexcept {
    OpenWarpConfig c{};
    c.magic = OPENWARP_SHARED_MAGIC;
    c.version = OPENWARP_SHARED_VERSION;
    c.structSize = sizeof(OpenWarpConfig);
    c.updateCounter = 1;
    c.enabled = 1;
    c.toggleHotkeyVK = 0x77; // VK_F8
    c.frameStartOffsetMs = 8.0f;
    c.mouseSensitivityScaleX = 0.10f;
    c.mouseSensitivityScaleY = 0.10f;
    c.edgeMode = EdgeClamp;
    c.maxShiftPixelsX = 160;
    c.maxShiftPixelsY = 120;
    c.invertY = 0;
    c.autoPauseOnCursorVisible = 1;
    c.autoPauseOnFocusLost = 1;
    return c;
}

inline OpenWarpConfig OpenWarpSanitizeConfig(OpenWarpConfig c) noexcept {
    if (c.toggleHotkeyVK == 0 || c.toggleHotkeyVK > 0xFE) c.toggleHotkeyVK = 0x77;
    if (!(c.frameStartOffsetMs >= 0.0f && c.frameStartOffsetMs <= 50.0f)) c.frameStartOffsetMs = 8.0f;
    if (!(c.mouseSensitivityScaleX >= 0.001f && c.mouseSensitivityScaleX <= 10.0f)) c.mouseSensitivityScaleX = 0.10f;
    if (!(c.mouseSensitivityScaleY >= 0.001f && c.mouseSensitivityScaleY <= 10.0f)) c.mouseSensitivityScaleY = 0.10f;
    if (c.edgeMode > EdgeFadeToBlack) c.edgeMode = EdgeClamp;
    if (c.maxShiftPixelsX < 0) c.maxShiftPixelsX = 0;
    if (c.maxShiftPixelsX > 256) c.maxShiftPixelsX = 256;
    if (c.maxShiftPixelsY < 0) c.maxShiftPixelsY = 0;
    if (c.maxShiftPixelsY > 256) c.maxShiftPixelsY = 256;
    c.invertY = c.invertY ? 1u : 0u;
    c.autoPauseOnCursorVisible = c.autoPauseOnCursorVisible ? 1u : 0u;
    c.autoPauseOnFocusLost = c.autoPauseOnFocusLost ? 1u : 0u;
    c.enabled = c.enabled ? 1u : 0u;
    return c;
}

// Seqlock reader for structures whose first 16 bytes are {magic, version, structSize, headerReserved}
// and which have a uint64_t seq at offset 16. Returns false on header mismatch or writer starvation.
template <typename T>
inline bool OpenWarpReadSeqlock(const T* shared, T* out) noexcept {
    static_assert(std::is_trivially_copyable_v<T>);
    if (!shared || !out) return false;
    auto* seqPtr = const_cast<uint64_t*>(&shared->seq);
    auto seq = std::atomic_ref<uint64_t>(*seqPtr);
    for (int attempt = 0; attempt < 128; ++attempt) {
        const uint64_t s1 = seq.load(std::memory_order_acquire);
        if ((s1 & 1u) != 0) continue;
        std::atomic_thread_fence(std::memory_order_seq_cst);
        T tmp;
        std::memcpy(&tmp, shared, sizeof(T));
        std::atomic_thread_fence(std::memory_order_seq_cst);
        const uint64_t s2 = seq.load(std::memory_order_acquire);
        if (s1 != s2) continue;
        *out = tmp;
        return OpenWarpValidateHeader(tmp.magic, tmp.version, tmp.structSize, static_cast<uint32_t>(sizeof(T)));
    }
    return false;
}

// Seqlock writer primitives (single writer only).
// Begin publishes odd (previous even + 1); end publishes even (previous + 2).
template <typename T>
inline uint64_t OpenWarpSeqlockStartWrite(T* shared) noexcept {
    auto seq = std::atomic_ref<uint64_t>(shared->seq);
    uint64_t s = seq.load(std::memory_order_relaxed);
    if (s & 1u) s += 1u; // recover from a crashed writer
    seq.store(s + 1u, std::memory_order_release);
    std::atomic_thread_fence(std::memory_order_release);
    return s;
}

template <typename T>
inline void OpenWarpSeqlockEndWrite(T* shared, uint64_t previousEvenSeq) noexcept {
    std::atomic_thread_fence(std::memory_order_release);
    auto seq = std::atomic_ref<uint64_t>(shared->seq);
    seq.store(previousEvenSeq + 2u, std::memory_order_release);
}

// ---- Input ring helpers ----------------------------------------------------

inline bool OpenWarpInputHeaderValid(const OpenWarpInputBuffer* buf) noexcept {
    return buf && OpenWarpValidateHeader(buf->magic, buf->version, buf->structSize, sizeof(OpenWarpInputBuffer))
        && buf->capacity == OPENWARP_INPUT_CAPACITY;
}

inline bool OpenWarpReadInputEntry(const OpenWarpInputBuffer* buf, uint64_t seq, OpenWarpInputEntry* out) noexcept {
    if (!buf || !out || seq == 0) return false;
    const OpenWarpInputEntry& slot = buf->entries[seq % OPENWARP_INPUT_CAPACITY];
    auto slotSeq = std::atomic_ref<uint64_t>(const_cast<uint64_t&>(slot.seq));
    for (int attempt = 0; attempt < 8; ++attempt) {
        const uint64_t s1 = slotSeq.load(std::memory_order_acquire);
        if (s1 != seq) return false;
        std::atomic_thread_fence(std::memory_order_seq_cst);
        OpenWarpInputEntry tmp{};
        tmp.seq = s1;
        tmp.timestamp = slot.timestamp;
        tmp.dx = slot.dx;
        tmp.dy = slot.dy;
        tmp.flags = slot.flags;
        tmp.reserved = 0;
        std::atomic_thread_fence(std::memory_order_seq_cst);
        const uint64_t s2 = slotSeq.load(std::memory_order_acquire);
        if (s2 == seq) {
            *out = tmp;
            return true;
        }
    }
    return false;
}

struct OpenWarpInputWindow {
    int64_t  dx = 0;
    int64_t  dy = 0;
    uint32_t sampleCount = 0;
    uint32_t validSamples = 0;
    uint64_t latestTimestamp = 0;
    uint64_t writeCountSnapshot = 0;
};

// Sums all valid samples with timestamp in [windowStartQpc, windowEndQpc].
// Reads newest-to-oldest and stops at the first sample older than the window.
inline OpenWarpInputWindow OpenWarpReadInputWindow(
    const OpenWarpInputBuffer* buf,
    uint64_t windowStartQpc,
    uint64_t windowEndQpc) noexcept
{
    OpenWarpInputWindow result{};
    if (!OpenWarpInputHeaderValid(buf)) return result;

    auto writeRef = std::atomic_ref<uint64_t>(const_cast<uint64_t&>(buf->writeCount));
    const uint64_t writeCount = writeRef.load(std::memory_order_acquire);
    result.writeCountSnapshot = writeCount;
    if (writeCount == 0) return result;

    const uint64_t oldest = (writeCount >= OPENWARP_INPUT_CAPACITY) ? (writeCount - OPENWARP_INPUT_CAPACITY + 1u) : 1u;
    for (uint64_t seq = writeCount; seq >= oldest && seq > 0; --seq) {
        OpenWarpInputEntry e{};
        const bool ok = OpenWarpReadInputEntry(buf, seq, &e);
        // A slot overwritten by a newer lap is simply skipped; keep scanning older slots.
        if (!ok) {
            if (seq == oldest) break;
            continue;
        }
        if (e.timestamp > windowEndQpc) continue;
        if (e.timestamp < windowStartQpc) break;
        result.dx += static_cast<int64_t>(e.dx);
        result.dy += static_cast<int64_t>(e.dy);
        result.sampleCount++;
        result.validSamples++;
        if (e.timestamp > result.latestTimestamp) result.latestTimestamp = e.timestamp;
        if (seq == oldest) break;
    }
    return result;
}

inline bool OpenWarpInputHelperAlive(const OpenWarpInputBuffer* buf, uint64_t qpcNow, uint64_t maxAgeSeconds = 2) noexcept {
    if (!OpenWarpInputHeaderValid(buf) || buf->status != InputRunning || buf->qpcFrequency == 0) return false;
    const uint64_t hb = std::atomic_ref<uint64_t>(const_cast<uint64_t&>(buf->heartbeatTimestamp)).load(std::memory_order_acquire);
    if (hb == 0 || qpcNow < hb) return false;
    return (qpcNow - hb) <= (buf->qpcFrequency * maxAgeSeconds);
}

} // namespace OpenWarp
