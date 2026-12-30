// Dummy compilation unit for OpenWarp.Core static library
// This library only provides the shared header OpenWarpShared.h

#include "OpenWarpShared.h"

namespace OpenWarp {
    // Force symbol emission for static library
    constexpr uint32_t GetMagic() { return OPENWARP_MAGIC; }
    constexpr uint32_t GetVersion() { return OPENWARP_VERSION; }
    constexpr size_t GetConfigSize() { return SHARED_CONFIG_SIZE; }
    constexpr size_t GetTelemetrySize() { return SHARED_TELEMETRY_SIZE; }
}