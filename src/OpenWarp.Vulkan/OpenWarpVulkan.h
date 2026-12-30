#pragma once

// OpenWarp.Vulkan - Vulkan Implicit Layer Stub
// Grundgerüst für vkQueuePresentKHR Hook
// Vollständige Implementierung folgt in Schritt 2

#include "OpenWarpShared.h"
#include <vulkan/vulkan.h>

namespace OpenWarp::Vulkan {

// -----------------------------------------------------------------------------
// Layer Entry Points (Vulkan Implicit Layer Interface)
// -----------------------------------------------------------------------------
VK_LAYER_EXPORT VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLayerInterfaceVersion(
    VkNegotiateLayerInterfaceVersionInfo* pVersionInfo
);

VK_LAYER_EXPORT VKAPI_ATTR VkResult VKAPI_CALL vkGetDeviceProcAddr(
    VkDevice device,
    const char* pName,
    PFN_vkVoidFunction* ppProcAddr
);

// -----------------------------------------------------------------------------
// Hook Functions
// -----------------------------------------------------------------------------
VKAPI_ATTR VkResult VKAPI_CALL HookedQueuePresentKHR(
    VkQueue queue,
    const VkPresentInfoKHR* pPresentInfo
);

// -----------------------------------------------------------------------------
// Layer Management
// -----------------------------------------------------------------------------
class LayerManager {
public:
    static LayerManager& Instance() noexcept;

    VkResult Initialize() noexcept;
    void Shutdown() noexcept;

    // Original Function Pointers
    PFN_vkQueuePresentKHR OriginalQueuePresentKHR = nullptr;

private:
    LayerManager() = default;
    ~LayerManager() = default;
    LayerManager(const LayerManager&) = delete;
    LayerManager& operator=(const LayerManager&) = delete;

    bool m_Initialized = false;
};

} // namespace OpenWarp::Vulkan