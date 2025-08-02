#pragma once

#include "vulkan_common.h"

#include "core/app/window/window.h"

namespace Tabby {

class VulkanPhysicalDevice;

class VulkanSurface {
public:
    VulkanSurface(Shared<Window> window, Shared<VulkanPhysicalDevice> physical_device);

    void Destroy();

    VkSurfaceKHR GetVkSurface() { return m_Surface; }
    VkSurfaceFormatKHR GetVkSurfaceFormat() const { return m_SurfaceFormat; }
    bool SupportsMailboxPresentation() const { return m_SupportsMailboxPresentation; }

private:
    VkSurfaceKHR m_Surface;
    VkSurfaceFormatKHR m_SurfaceFormat;
    bool m_SupportsMailboxPresentation;
};

}
