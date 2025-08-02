#include "vulkan_swapchain.h"
#include "vulkan_graphics_context.h"
#include "vulkan_device.h"
#include "core/app/window/window.h"

namespace Tabby {

// INFO: To handle screen orientation, i am setting VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR to preTransform.
//       This causes swapchain to return VK_SUBOPTIMAL_KHR, which greatly impacts the performance.
//       Hence, it will be ignored.
//
// TODO: Fix application crashing on Android when window is out of focus or phone gets locked.

VulkanSwapchain::VulkanSwapchain(const VulkanSwapchainSpecification& spec)
    : m_Swapchain(VK_NULL_HANDLE)
    , m_Specification(spec)
{
}

VulkanSwapchain::~VulkanSwapchain()
{
}

void VulkanSwapchain::CreateSwapchain(const VulkanSwapchainSpecification& spec)
{

    auto device = VulkanGraphicsContext::Get()->GetDevice();
    const auto& indices = VulkanGraphicsContext::Get()->GetDevice()->GetPhysicalDevice()->GetQueueFamilyIndices();

    VkSurfaceCapabilitiesKHR surface_capabilities = {};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device->GetPhysicalDevice()->GetVkPhysicalDevice(), spec.surface->GetVkSurface(), &surface_capabilities);

    m_SwachainImageCount = surface_capabilities.minImageCount + 1;

    if (surface_capabilities.maxImageCount > 0 && m_SwachainImageCount > surface_capabilities.maxImageCount) {
        m_SwachainImageCount = surface_capabilities.maxImageCount;
    }

    m_Specification = spec;
    m_Images.reserve(m_SwachainImageCount);

    UIntVector2 extent = spec.extent;
    extent.x = std::clamp(extent.x, surface_capabilities.minImageExtent.width, surface_capabilities.currentExtent.width);
    extent.y = std::clamp(extent.y, surface_capabilities.minImageExtent.height, surface_capabilities.currentExtent.height);

    VkSwapchainKHR old_swapchain = m_Swapchain;

    VkCompositeAlphaFlagBitsKHR composite = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (surface_capabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) {
        composite = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    } else if (surface_capabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) {
        composite = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    } else if (surface_capabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR) {
        composite = VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR;
    } else if (surface_capabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR) {
        composite = VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR;
    }

    VkSwapchainCreateInfoKHR swapchain_create_info = {};
    swapchain_create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchain_create_info.surface = spec.surface->GetVkSurface();
    swapchain_create_info.imageFormat = spec.surface->GetVkSurfaceFormat().format;
    swapchain_create_info.imageColorSpace = spec.surface->GetVkSurfaceFormat().colorSpace;
    swapchain_create_info.minImageCount = m_SwachainImageCount;
    swapchain_create_info.imageExtent = { extent.x, extent.y };
    swapchain_create_info.imageArrayLayers = 1;
    swapchain_create_info.compositeAlpha = composite;
    swapchain_create_info.clipped = VK_TRUE;
    swapchain_create_info.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    swapchain_create_info.preTransform = surface_capabilities.currentTransform;

    // Check comment above
#ifdef TB_PLATFORM_ANDROID
    swapchain_create_info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
#endif
    swapchain_create_info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    swapchain_create_info.oldSwapchain = old_swapchain;

    uint32_t queue_indices[] = { indices.graphics.value(), indices.present.value() };
    if (indices.graphics != indices.present) {
        swapchain_create_info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        swapchain_create_info.queueFamilyIndexCount = 2;
        swapchain_create_info.pQueueFamilyIndices = queue_indices;
    } else {
        swapchain_create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    if (spec.surface->SupportsMailboxPresentation()) {
        swapchain_create_info.presentMode = m_Specification.vsync ? VK_PRESENT_MODE_FIFO_KHR : VK_PRESENT_MODE_MAILBOX_KHR;
    }

    VK_CHECK_RESULT(vkCreateSwapchainKHR(device->GetVkDevice(), &swapchain_create_info, nullptr, &m_Swapchain));

    VK_CHECK_RESULT(vkGetSwapchainImagesKHR(device->GetVkDevice(), m_Swapchain, (uint32_t*)&m_SwachainImageCount, nullptr));

    m_Images.reserve(m_SwachainImageCount);
    std::vector<VkImage> pure_swapchain_images(m_SwachainImageCount);

    VK_CHECK_RESULT(vkGetSwapchainImagesKHR(device->GetVkDevice(), m_Swapchain, (uint32_t*)&m_SwachainImageCount, pure_swapchain_images.data()));

    VulkanDeviceCmdBuffer image_layout_transition_command_buffer = device->AllocateTransientCmdBuffer();

    for (auto& image : m_Images) {
        vkDestroyImageView(device->GetVkDevice(), image->GetVkImageView(), nullptr);
    }

    m_Images.clear();

    for (auto& image : pure_swapchain_images) {
        VkImageView image_view = VK_NULL_HANDLE;

        VkImageViewCreateInfo image_view_create_info = {};
        image_view_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        image_view_create_info.image = image;
        image_view_create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        image_view_create_info.format = spec.surface->GetVkSurfaceFormat().format;
        image_view_create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        image_view_create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        image_view_create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        image_view_create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        image_view_create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        image_view_create_info.subresourceRange.baseArrayLayer = 0;
        image_view_create_info.subresourceRange.layerCount = 1;
        image_view_create_info.subresourceRange.baseMipLevel = 0;
        image_view_create_info.subresourceRange.levelCount = 1;

        VK_CHECK_RESULT(vkCreateImageView(device->GetVkDevice(), &image_view_create_info, nullptr, &image_view));

        ImageSpecification swapchain_image_spec = {};
        swapchain_image_spec.extent = { extent.x, extent.y, 1 };
        swapchain_image_spec.usage = ImageUsage::RENDER_TARGET;
        swapchain_image_spec.type = ImageType::TYPE_2D;
        swapchain_image_spec.format = convertVk(spec.surface->GetVkSurfaceFormat().format);

        m_Images.push_back(CreateShared<VulkanImage>(swapchain_image_spec, image, image_view));
        m_Images.back()->SetLayout(&image_layout_transition_command_buffer, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    }

    device->ExecuteTransientCmdBuffer(image_layout_transition_command_buffer, true);

    if (old_swapchain) [[likely]] {
        vkDestroySwapchainKHR(device->GetVkDevice(), old_swapchain, nullptr);
    }

    // TB_CORE_TRACE(
    //     "Created renderer swapchain. Spec - extent: {0}x{1}, VSync: {2}, image count: {3}",
    //     spec.extent.x,
    //     spec.extent.y,
    //     spec.vsync ? "on" : "off",
    //     m_SwachainImageCount);
}

void VulkanSwapchain::CreateSyncObjects(const VulkanSwapchainSpecification& spec)
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    m_Specification = spec;
    m_AcquireSemaphores.reserve(spec.frames_in_flight);
    m_PresentSemaphores.reserve(m_SwachainImageCount);

    VkSemaphoreCreateInfo semaphore_create_info = {};
    semaphore_create_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    for (int i = 0; i < m_Specification.frames_in_flight; i++) {
        VkSemaphore acquire_semaphore = VK_NULL_HANDLE;

        VK_CHECK_RESULT(vkCreateSemaphore(device->GetVkDevice(), &semaphore_create_info, nullptr, &acquire_semaphore));

        VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_SEMAPHORE, (uint64_t)acquire_semaphore, fmt::format("acquire_semaphore_{}", i));

        m_AcquireSemaphores.push_back(acquire_semaphore);
    }

    for (int i = 0; i < m_SwachainImageCount; i++) {
        VkSemaphore present_semaphore = VK_NULL_HANDLE;

        VK_CHECK_RESULT(vkCreateSemaphore(device->GetVkDevice(), &semaphore_create_info, nullptr, &present_semaphore));

        VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_SEMAPHORE, (uint64_t)present_semaphore, fmt::format("present_semaphore_{}", i));

        m_PresentSemaphores.push_back(present_semaphore);
    }

    m_Fences.reserve(spec.frames_in_flight);

    m_AcquireSemaphores.shrink_to_fit();
    m_PresentSemaphores.shrink_to_fit();
    m_Fences.shrink_to_fit();

    VkFenceCreateInfo fence_create_info = {};
    fence_create_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence_create_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (int i = 0; i < spec.frames_in_flight; i++) {
        VkFence fence;
        VK_CHECK_RESULT(vkCreateFence(device->GetVkDevice(), &fence_create_info, nullptr, &fence));

        VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_FENCE, (uint64_t)fence, fmt::format("fence_{}", i));

        m_Fences.push_back(fence);
    }
}

void VulkanSwapchain::Destroy()
{
    Shared<VulkanDevice> device = VulkanGraphicsContext::Get()->GetDevice();

    vkDeviceWaitIdle(device->GetVkDevice());
    for (auto& image : m_Images) {
        vkDestroyImageView(device->GetVkDevice(), image->GetVkImageView(), nullptr);
    }

    vkDestroySwapchainKHR(device->GetVkDevice(), m_Swapchain, nullptr);

    for (auto& semaphore : m_AcquireSemaphores) {
        vkDestroySemaphore(device->GetVkDevice(), semaphore, nullptr);
    }

    for (auto& semaphore : m_PresentSemaphores) {
        vkDestroySemaphore(device->GetVkDevice(), semaphore, nullptr);
    }

    for (auto& fence : m_Fences) {
        vkDestroyFence(device->GetVkDevice(), fence, nullptr);
    }

    m_Swapchain = VK_NULL_HANDLE;
}

void VulkanSwapchain::SetVSync(bool vsync)
{
    if (m_Specification.vsync == vsync)
        return;

    m_Specification.vsync = vsync;

    VulkanSwapchainSpecification current_spec = GetSpecification();
    VulkanSwapchainSpecification new_spec = current_spec;
    new_spec.vsync = vsync;

    CreateSwapchain(new_spec);
}

bool VulkanSwapchain::BeginFrame()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    VK_CHECK_RESULT(vkWaitForFences(device->GetVkDevice(), 1, &m_Fences[m_CurrentFrameIndex], VK_TRUE, UINT64_MAX));

    VkResult acquisition_result = vkAcquireNextImageKHR(
        device->GetVkDevice(),
        m_Swapchain,
        UINT64_MAX,
        m_AcquireSemaphores[m_CurrentFrameIndex],
        VK_NULL_HANDLE,
        &m_CurrentImageIndex);

    if (acquisition_result == VK_ERROR_OUT_OF_DATE_KHR) {
        VulkanSwapchainSpecification new_spec = GetSpecification();
        new_spec.extent = m_Specification.main_window->GetWindowSizeInPixels();

        vkQueueWaitIdle(device->GetPresentQueue());

        CreateSwapchain(new_spec);
        return false;
    }

    VK_CHECK_RESULT(vkResetFences(device->GetVkDevice(), 1, &m_Fences[m_CurrentFrameIndex]));

    return true;
}

void VulkanSwapchain::EndFrame()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    VkPresentInfoKHR present_info = {};
    present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present_info.pImageIndices = &m_CurrentImageIndex;
    present_info.swapchainCount = 1;
    present_info.pSwapchains = &m_Swapchain;
    present_info.waitSemaphoreCount = 1;
    present_info.pWaitSemaphores = &m_PresentSemaphores[m_CurrentImageIndex];
    present_info.pResults = nullptr;

    VkResult present_result = vkQueuePresentKHR(device->GetPresentQueue(), &present_info);

    // Check comment above
#ifdef TB_PLATFORM_ANDROID
    if (present_result == VK_SUBOPTIMAL_KHR)
        present_result = VK_SUCCESS;
#endif // TB_PLATFORM_ANDROID

    if (present_result == VK_ERROR_OUT_OF_DATE_KHR || present_result == VK_SUBOPTIMAL_KHR || m_Specification.extent != m_Specification.main_window->GetWindowSizeInPixels()) {

        VulkanSwapchainSpecification new_spec = GetSpecification();
        new_spec.extent = m_Specification.main_window->GetWindowSizeInPixels();

        vkQueueWaitIdle(device->GetGraphicsQueue());

        CreateSwapchain(new_spec);
    }

    m_CurrentFrameIndex = (m_CurrentFrameIndex + 1) % m_Specification.frames_in_flight;
}

}
