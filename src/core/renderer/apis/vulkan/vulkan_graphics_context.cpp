#include "vulkan_graphics_context.h"
#include "vulkan_memory_allocator.h"
#include "vulkan_debug_util.h"

#include "core/app/application.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

namespace Tabby {

VulkanGraphicsContext::VulkanGraphicsContext(const RendererConfig& config)
{

    auto main_window = Application::Get()->GetWindowManager()->GetWindow("main");
    TB_CORE_ASSERT_TAGGED(!s_Instance, "Graphics context is already initialized.");

#ifdef TB_PLATFORM_ANDROID
    TB_CORE_ASSERT_TAGGED(InitVulkan(), "Vulkan is not available.");
#endif // TB_PLATFORM_ANDROID

    s_Instance = this;

    VkApplicationInfo appInfo {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Tabby Engine App";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 0, 1);
    appInfo.pEngineName = "Tabby Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 0, 1);
    appInfo.apiVersion = VK_API_VERSION_1_0;

    std::vector<const char*> extensions = GetVulkanExtensions();
    std::vector<const char*> layers = GetVulkanLayers();

    VkInstanceCreateInfo createInfo {};

#if TB_DEBUG
    VkDebugUtilsMessengerCreateInfoEXT messenger_create_info = VulkanDebugUtils::GetMessengerCreateInfo();
    createInfo.pNext = &messenger_create_info;
#endif
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledLayerCount = layers.size();
    createInfo.ppEnabledLayerNames = layers.data();
#if defined(TB_PLATFORM_MACOS)
    extensions.emplace_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
    createInfo.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif
    createInfo.enabledExtensionCount = extensions.size();
    createInfo.ppEnabledExtensionNames = extensions.data();

    VK_CHECK_RESULT(vkCreateInstance(&createInfo, nullptr, &m_VulkanInstance));

    m_DebugUtils = CreateShared<VulkanDebugUtils>(this);

    VkPhysicalDeviceFeatures device_features = {};
    device_features.samplerAnisotropy = true;
    device_features.sampleRateShading = true;

    Shared<VulkanPhysicalDevice> device = VulkanPhysicalDevice::Select(this);
    m_Surface = CreateShared<VulkanSurface>(main_window, device);
    device->CreateIndices();

    m_Device = CreateShared<VulkanDevice>(device, std::forward<VkPhysicalDeviceFeatures>(device_features));

    VulkanMemoryAllocator::Init();

    VulkanSwapchainSpecification swapchain_spec = {};
    swapchain_spec.surface = m_Surface;
    swapchain_spec.main_window = main_window;
    swapchain_spec.frames_in_flight = config.frames_in_flight;
    swapchain_spec.extent = main_window->GetWindowSizeInPixels();
    swapchain_spec.vsync = config.vsync;

    m_Swapchain = CreateShared<VulkanSwapchain>(swapchain_spec);
    m_Swapchain->CreateSwapchain(swapchain_spec);
    m_Swapchain->CreateSyncObjects(swapchain_spec);
}

VulkanGraphicsContext::~VulkanGraphicsContext() { Destroy(); }

void VulkanGraphicsContext::Destroy()
{
    vkDeviceWaitIdle(m_Device->GetVkDevice());

    VulkanMemoryAllocator::Destroy();
    m_Swapchain->Destroy();
    m_Surface->Destroy();
    m_Device->Destroy();
#if TB_DEBUG
    m_DebugUtils->Destroy(this);
#endif // TB_DEBUG

    if (m_VulkanInstance != VK_NULL_HANDLE) {
        vkDestroyInstance(m_VulkanInstance, nullptr);
        m_VulkanInstance = VK_NULL_HANDLE;
    }
}

std::vector<const char*> VulkanGraphicsContext::GetVulkanExtensions()
{
    uint32_t extension_count = 0;
    const char* const* sdl_extensions;
    sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&extension_count);

    std::vector<const char*> extensions(sdl_extensions,
        sdl_extensions + extension_count);

#ifdef TB_DEBUG
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif // TB_DEBUG

    return extensions;
}

std::vector<const char*> VulkanGraphicsContext::GetVulkanLayers()
{

    uint32_t property_count = 0;
    vkEnumerateInstanceLayerProperties(&property_count, nullptr);

    std::vector<VkLayerProperties> layer_properties(property_count);
    vkEnumerateInstanceLayerProperties(&property_count, layer_properties.data());

    std::vector<const char*> layers;
#ifdef TB_DEBUG
    layers.push_back("VK_LAYER_KHRONOS_validation");
#endif // TB_DEBUG

    return layers;
}
}
