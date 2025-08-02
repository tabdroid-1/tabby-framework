#include "vulkan_device.h"

#include "vulkan_graphics_context.h"

namespace Tabby {

// ===============
// PHYSICAL DEVICE
// ===============

Shared<VulkanPhysicalDevice> VulkanPhysicalDevice::Select(VulkanGraphicsContext* ctx)
{
    return std::make_shared<VulkanPhysicalDevice>(ctx);
}

VulkanPhysicalDevice::VulkanPhysicalDevice(VulkanGraphicsContext* ctx)
    : m_PhysicalDevice(VK_NULL_HANDLE)
    , m_Indices()
{
    VkInstance vk_instance = ctx->GetVkInstance();

    uint32_t physical_device_count = 0;
    vkEnumeratePhysicalDevices(vk_instance, &physical_device_count, nullptr);

    std::vector<VkPhysicalDevice> physical_devices(physical_device_count);
    vkEnumeratePhysicalDevices(vk_instance, &physical_device_count, physical_devices.data());

    uint32_t* device_scores = new uint32_t[physical_device_count];
    memset(device_scores, 0, sizeof(uint32_t) * physical_device_count); // init memory

    uint32_t index = 0;
    for (auto& device : physical_devices) {
        VkPhysicalDeviceProperties device_props = {};
        VkPhysicalDeviceMemoryProperties device_memory_props = {};

        vkGetPhysicalDeviceProperties(device, &device_props);
        vkGetPhysicalDeviceMemoryProperties(device, &device_memory_props);

        switch (device_props.deviceType) {
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
            device_scores[index] += 50;
            break;
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
            device_scores[index] += 5;
            break;
        default:
            break;
        }

        uint64_t device_memory_size = 0;
        for (int i = 0; i < device_memory_props.memoryHeapCount; i++) {
            device_memory_size += device_memory_props.memoryHeaps[i].size;
        }

        device_scores[index] += device_memory_size / 500'000'000;

        index++;
    }

    uint32_t suitable_device_index = 0;
    for (int i = 0; i < physical_device_count; i++) {
        if (device_scores[i] > device_scores[suitable_device_index])
            suitable_device_index = i;
    }

    delete[] device_scores;

    m_PhysicalDevice = physical_devices[suitable_device_index];

    m_DeviceProps = {};

    vkGetPhysicalDeviceProperties(m_PhysicalDevice, &m_DeviceProps);

    TB_CORE_TRACE("Selected Vulkan device: {0}", m_DeviceProps.deviceName);
}

void VulkanPhysicalDevice::CreateIndices()
{
    auto surface = VulkanGraphicsContext::Get()->GetSurface();

    uint32_t queue_family_property_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &queue_family_property_count, nullptr);

    std::vector<VkQueueFamilyProperties> queue_family_properties(queue_family_property_count);
    vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &queue_family_property_count, queue_family_properties.data());

    int i = 0;
    for (const auto& queue_family : queue_family_properties) {
        if (queue_family.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            m_Indices.graphics = i;
        }

        VkBool32 present_support = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(m_PhysicalDevice, i, surface->GetVkSurface(), &present_support);

        if (present_support) {
            m_Indices.present = i;
        }

        if (m_Indices.IsComplete()) {
            break;
        }

        i++;
    }
}

VulkanPhysicalDevice::~VulkanPhysicalDevice()
{
}

std::vector<VkPhysicalDevice> VulkanPhysicalDevice::List(VulkanGraphicsContext* ctx)
{
    uint32_t physical_device_count = 0;
    vkEnumeratePhysicalDevices(ctx->GetVkInstance(), &physical_device_count, nullptr);

    std::vector<VkPhysicalDevice> devices(physical_device_count);
    vkEnumeratePhysicalDevices(ctx->GetVkInstance(), &physical_device_count, devices.data());

    return devices;
}

bool VulkanPhysicalDevice::IsExtensionSupported(const std::string& extension) const
{
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(m_PhysicalDevice, nullptr, &count, nullptr);

    std::vector<VkExtensionProperties> supported_extensions(count);
    vkEnumerateDeviceExtensionProperties(m_PhysicalDevice, nullptr, &count, supported_extensions.data());

    for (const auto& supported_ext : supported_extensions) {
        if (!strcmp(supported_ext.extensionName, extension.c_str())) {
            return true;
        }
    }

    TB_CORE_ERROR("Vulkan device extension \"{0}\" is not supported!", extension.c_str());

    return false;
}

// ==============
// LOGICAL DEVICE
// ==============
VulkanDevice::VulkanDevice(Shared<VulkanPhysicalDevice> physical_device, const VkPhysicalDeviceFeatures& enabled_features)
    : m_Device(VK_NULL_HANDLE)
    , m_PhysicalDevice(physical_device)
    , m_GraphicsQueue(VK_NULL_HANDLE)
    , m_PresentQueue(VK_NULL_HANDLE)
{
    const float prioriry = 1.0f;

    std::set<uint32_t> unique_queue_families = { physical_device->GetQueueFamilyIndices().graphics.value(), physical_device->GetQueueFamilyIndices().present.value() };

    VkPhysicalDeviceFeatures supported_device_features = {};
    vkGetPhysicalDeviceFeatures(m_PhysicalDevice->GetVkPhysicalDevice(), &supported_device_features);

    std::vector<VkDeviceQueueCreateInfo> queue_create_infos;
    for (uint32_t queue_family : unique_queue_families) {
        VkDeviceQueueCreateInfo queue_create_info {};
        queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_create_info.queueFamilyIndex = queue_family;
        queue_create_info.queueCount = 1;
        queue_create_info.pQueuePriorities = &prioriry;
        queue_create_infos.push_back(queue_create_info);
    }

    std::vector<const char*> enabled_extensions = GetRequiredExtensions();

    VkDeviceCreateInfo device_create_info = {};
    device_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_create_info.pQueueCreateInfos = queue_create_infos.data();
    device_create_info.queueCreateInfoCount = queue_create_infos.size();
    device_create_info.pEnabledFeatures = &enabled_features;
    device_create_info.ppEnabledExtensionNames = enabled_extensions.data();
    device_create_info.enabledExtensionCount = enabled_extensions.size();

    VK_CHECK_RESULT(vkCreateDevice(m_PhysicalDevice->GetVkPhysicalDevice(), &device_create_info, nullptr, &m_Device));
    vkGetDeviceQueue(m_Device, m_PhysicalDevice->GetQueueFamilyIndices().graphics.value(), 0, &m_GraphicsQueue);
    vkGetDeviceQueue(m_Device, m_PhysicalDevice->GetQueueFamilyIndices().present.value(), 0, &m_PresentQueue);

    // VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_QUEUE, (uint64_t)m_GraphicsQueue, "graphics_queue");
    // VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_QUEUE, (uint64_t)m_PresentQueue, "present_queue");

    VkCommandPoolCreateInfo cmd_pool_create_info = {};
    cmd_pool_create_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cmd_pool_create_info.queueFamilyIndex = m_PhysicalDevice->GetQueueFamilyIndices().graphics.value();
    cmd_pool_create_info.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;

    VK_CHECK_RESULT(vkCreateCommandPool(m_Device, &cmd_pool_create_info, nullptr, &m_CmdPool));
}

VulkanDevice::~VulkanDevice()
{
    Destroy();
}

void VulkanDevice::Destroy()
{

    if (m_CmdPool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(m_Device, m_CmdPool, nullptr);
        m_CmdPool = VK_NULL_HANDLE;
    }

    if (m_Device != VK_NULL_HANDLE) {
        vkDestroyDevice(m_Device, nullptr);
        m_Device = VK_NULL_HANDLE;
    }
}

VulkanDeviceCmdBuffer VulkanDevice::AllocateTransientCmdBuffer()
{
    VulkanDeviceCmdBuffer cmd_buffer = VulkanDeviceCmdBuffer();
    cmd_buffer.Begin();

    return cmd_buffer;
}

void VulkanDevice::ExecuteTransientCmdBuffer(VulkanDeviceCmdBuffer cmd_buffer, bool wait /*= false*/) const
{
    cmd_buffer.End();
    cmd_buffer.Execute(true); // TODO: make such feature that cmd buffer can be launched asynchronously and will be self-destroyed on work finished
    cmd_buffer.Destroy();
}

std::vector<const char*> VulkanDevice::GetRequiredExtensions()
{
    std::vector<const char*> extensions;

    TB_CORE_ASSERT_TAGGED(m_PhysicalDevice->IsExtensionSupported(VK_KHR_SWAPCHAIN_EXTENSION_NAME), "(Vulkan) Swapchain is not supported.");
    extensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

    TB_CORE_ASSERT_TAGGED(m_PhysicalDevice->IsExtensionSupported("VK_KHR_maintenance1"), "(Vulkan) VK_KHR_maintenance1 is not supported.");
    extensions.push_back("VK_KHR_maintenance1");

#if defined(TB_PLATFORM_MACOS)
    extensions.emplace_back("VK_KHR_portability_subset");
#endif

    TB_CORE_TRACE("Enabled Vulkan device extensions:");
    for (auto& ext : extensions) {
        TB_CORE_TRACE("\t{0}", ext);
    }

    return extensions;
}

}
