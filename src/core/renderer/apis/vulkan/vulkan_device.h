#pragma once

#include "vulkan_common.h"

#include "vulkan_device_cmd_buffer.h"

namespace Tabby {

class VulkanGraphicsContext;

struct QueueFamilyIndex {
    std::optional<uint32_t> graphics;
    std::optional<uint32_t> present;

    bool IsComplete()
    {
        return graphics.has_value() && present.has_value();
    }
};

class VulkanPhysicalDevice {
public:
    VulkanPhysicalDevice(VulkanGraphicsContext* ctx);
    ~VulkanPhysicalDevice();

    static Shared<VulkanPhysicalDevice> Select(VulkanGraphicsContext* ctx);
    static std::vector<VkPhysicalDevice> List(VulkanGraphicsContext* ctx);

    void CreateIndices();

    VkPhysicalDevice GetVkPhysicalDevice() const { return m_PhysicalDevice; }
    VkPhysicalDeviceProperties GetProperties() const { return m_DeviceProps; }
    QueueFamilyIndex GetQueueFamilyIndices() const { return m_Indices; }

    bool IsExtensionSupported(const std::string& extension) const;

private:
    VkPhysicalDevice m_PhysicalDevice;
    VkPhysicalDeviceProperties m_DeviceProps;
    QueueFamilyIndex m_Indices;
};

class VulkanDevice {
public:
    VulkanDevice(Shared<VulkanPhysicalDevice> physical_device, const VkPhysicalDeviceFeatures& features);
    ~VulkanDevice();
    void Destroy();

    VkDevice GetVkDevice() const { return m_Device; }
    Shared<VulkanPhysicalDevice> GetPhysicalDevice() const { return m_PhysicalDevice; }
    VkQueue GetGraphicsQueue() const { return m_GraphicsQueue; }
    VkQueue GetPresentQueue() const { return m_PresentQueue; }

    VulkanDeviceCmdBuffer AllocateTransientCmdBuffer();
    void ExecuteTransientCmdBuffer(VulkanDeviceCmdBuffer cmd_buffer, bool wait = false) const;

private:
    std::vector<const char*> GetRequiredExtensions();

private:
    VkDevice m_Device;
    Shared<VulkanPhysicalDevice> m_PhysicalDevice;
    VkQueue m_GraphicsQueue;
    VkQueue m_PresentQueue;

    VkCommandPool m_CmdPool;
    std::shared_mutex m_Mutex;
};

}
