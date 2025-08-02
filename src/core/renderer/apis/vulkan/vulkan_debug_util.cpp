#include "vulkan_graphics_context.h"
#include "vulkan_debug_util.h"

namespace Tabby {

VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData)
{
    switch (messageSeverity) {
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
        TB_CORE_TRACE("Vulkan validation layers: {}\n", pCallbackData->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
        TB_CORE_INFO("Vulkan validation layers: {}\n", pCallbackData->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
        TB_CORE_WARN("Vulkan validation layers: {}\n", pCallbackData->pMessage);
        break;
    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
        TB_CORE_ERROR("Vulkan validation layers: {}\n", pCallbackData->pMessage);
        break;
    default:
        break;
    }

    return VK_FALSE;
}

VulkanDebugUtils::VulkanDebugUtils(VulkanGraphicsContext* ctx)
    : m_Logger(VK_NULL_HANDLE)
{
#if TB_DEBUG
    VkDebugUtilsMessengerCreateInfoEXT messenger_info = GetMessengerCreateInfo();

    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(ctx->GetVkInstance(), "vkCreateDebugUtilsMessengerEXT");
    VK_CHECK_RESULT(func(ctx->GetVkInstance(), &messenger_info, nullptr, &m_Logger));
#endif
}

VulkanDebugUtils::~VulkanDebugUtils()
{
}

void VulkanDebugUtils::Destroy(VulkanGraphicsContext* ctx)
{
#if TB_DEBUG
    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(ctx->GetVkInstance(), "vkDestroyDebugUtilsMessengerEXT");
    func(ctx->GetVkInstance(), m_Logger, nullptr);
#endif
}

void VulkanDebugUtils::SetObjectLabel(VkObjectType object_type, uint64_t object_id, const std::string& name)
{
#if TB_DEBUG
    PFN_vkSetDebugUtilsObjectNameEXT vkSetDebugUtilsObjectNameEXT = (PFN_vkSetDebugUtilsObjectNameEXT)vkGetInstanceProcAddr(VulkanGraphicsContext::Get()->GetVkInstance(), "vkSetDebugUtilsObjectNameEXT");
    VkDebugUtilsObjectNameInfoEXT name_info = {};
    name_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
    name_info.objectType = object_type;
    name_info.objectHandle = object_id;
    name_info.pObjectName = name.c_str();

    vkSetDebugUtilsObjectNameEXT(VulkanGraphicsContext::Get()->GetDevice()->GetVkDevice(), &name_info);
#endif
}

VkDebugUtilsMessengerCreateInfoEXT VulkanDebugUtils::GetMessengerCreateInfo()
{
    VkDebugUtilsMessengerCreateInfoEXT messenger_info = {};
    messenger_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    messenger_info.pfnUserCallback = debugCallback;
    messenger_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    messenger_info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;

    return messenger_info;
}
}
