#pragma once

#include "vulkan_common.h"
#include "vulkan_surface.h"
#include "vulkan_image.h"

namespace Tabby {

class Window;

struct VulkanSwapchainSpecification {
    Shared<VulkanSurface> surface;
    Shared<Window> main_window;
    UIntVector2 extent;
    uint8_t frames_in_flight;
    bool vsync;
    bool use_depth;
};

class VulkanSwapchain {
public:
    VulkanSwapchain(const VulkanSwapchainSpecification& spec);
    ~VulkanSwapchain();

    void CreateSwapchain(const VulkanSwapchainSpecification& spec);
    void CreateSyncObjects(const VulkanSwapchainSpecification& spec);

    void Destroy();

    bool BeginFrame();
    void EndFrame();

    VkSwapchainKHR GetVkSwapchain() const { return m_Swapchain; }

    bool IsVSync() const { return m_Specification.vsync; };
    void SetVSync(bool vsync);

    VulkanSwapchainSpecification GetSpecification() { return m_Specification; }
    uint32_t GetCurrentFrameIndex() const { return m_CurrentFrameIndex; }
    uint32_t GetSwapchainImageCount() const { return m_SwachainImageCount; }

    VkSemaphore GetVkAcquireSemaphore() const { return m_AcquireSemaphores[m_CurrentFrameIndex]; }
    VkSemaphore GetVkPresentSemaphore() const { return m_PresentSemaphores[m_CurrentImageIndex]; }
    VkFence GetCurrentFence() const { return m_Fences[m_CurrentFrameIndex]; }
    Shared<Image> GetCurrentImage() { return ShareAs<Image>(m_Images[m_CurrentImageIndex]); };
    std::vector<Shared<VulkanImage>> GetImages() { return m_Images; };

private:
    VulkanSwapchainSpecification m_Specification;
    VkSwapchainKHR m_Swapchain;

    std::vector<Shared<VulkanImage>> m_Images;

    std::vector<VkSemaphore> m_AcquireSemaphores;
    std::vector<VkSemaphore> m_PresentSemaphores;
    std::vector<VkFence> m_Fences;

    uint32_t m_SwachainImageCount = 3;

    uint32_t m_CurrentFrameIndex = 0;
    uint32_t m_CurrentImageIndex = 0;
};

}
