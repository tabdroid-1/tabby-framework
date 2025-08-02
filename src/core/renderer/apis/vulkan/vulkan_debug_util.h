#pragma once

#include "vulkan_common.h"

namespace Tabby {

class VulkanGraphicsContext;

class VulkanDebugUtils {
public:
    VulkanDebugUtils(VulkanGraphicsContext* ctx);
    ~VulkanDebugUtils();

    void Destroy(VulkanGraphicsContext* ctx);

    void SetObjectLabel(VkObjectType object_type, uint64_t object_id, const std::string& name);

    static VkDebugUtilsMessengerCreateInfoEXT GetMessengerCreateInfo();

private:
    VkDebugUtilsMessengerEXT m_Logger;
};
}
