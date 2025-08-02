#include "vulkan_surface.h"
#include "vulkan_graphics_context.h"
#include "vulkan_device.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

namespace Tabby {

VulkanSurface::VulkanSurface(Shared<Window> window, Shared<VulkanPhysicalDevice> physical_device)
    : m_Surface(VK_NULL_HANDLE)
{

    VulkanGraphicsContext* ctx = VulkanGraphicsContext::Get();

    bool result = SDL_Vulkan_CreateSurface((SDL_Window*)window->GetSDLWindow(), ctx->GetVkInstance(), nullptr, &m_Surface);
    if (!result) {
        TB_CORE_ERROR("(SDL_Vulkan) Failed to create surface: {0}", SDL_GetError());
        TB_CORE_ASSERT(false);
    }

    uint32_t present_mode_count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device->GetVkPhysicalDevice(), m_Surface, &present_mode_count, nullptr);

    std::vector<VkPresentModeKHR> present_modes(present_mode_count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physical_device->GetVkPhysicalDevice(), m_Surface, &present_mode_count, present_modes.data());

    m_SupportsMailboxPresentation = false;
    for (auto& mode : present_modes) {
        if (mode == VK_PRESENT_MODE_MAILBOX_KHR)
            m_SupportsMailboxPresentation = true;
    }

    uint32_t surface_format_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device->GetVkPhysicalDevice(), m_Surface, &surface_format_count, nullptr);

    std::vector<VkSurfaceFormatKHR> surface_formats(surface_format_count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device->GetVkPhysicalDevice(), m_Surface, &surface_format_count, surface_formats.data());

    m_SurfaceFormat = surface_formats[0];

    for (auto& format : surface_formats) {
        if (format.format == VK_FORMAT_B8G8R8A8_UNORM && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            m_SurfaceFormat = format;
    }
}

void VulkanSurface::Destroy()
{
    VulkanGraphicsContext* ctx = VulkanGraphicsContext::Get();

    // TB_CORE_ASSERT_TAGGED(!m_Swapchain, "Attempted to destroy window surface, but associated swapchain was not destroyed yet");
    vkDestroySurfaceKHR(ctx->GetVkInstance(), m_Surface, nullptr);
}

}
