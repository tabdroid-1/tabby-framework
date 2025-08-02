#include "vulkan_common.h"

#include "vulkan_debug_util.h"
#include "vulkan_device.h"
#include "vulkan_swapchain.h"

#include "core/renderer/graphics_context.h"
#include "core/renderer/renderer.h"

namespace Tabby {

class VulkanGraphicsContext : public GraphicsContext {
public:
    VulkanGraphicsContext() { }
    VulkanGraphicsContext(const RendererConfig& config);
    ~VulkanGraphicsContext();
    void Destroy() override;

    static VulkanGraphicsContext* Get() { return s_Instance; }

    VkInstance GetVkInstance() const { return m_VulkanInstance; }
    Shared<VulkanDevice> GetDevice() const { return m_Device; }
    Shared<VulkanSurface> GetSurface() { return m_Surface; }
    Shared<VulkanSwapchain> GetSwapchain() { return m_Swapchain; }
    Shared<VulkanDebugUtils> GetDebugUtils() { return m_DebugUtils; }

private:
    static std::vector<const char*> GetVulkanExtensions();
    static std::vector<const char*> GetVulkanLayers();

private:
    inline static VulkanGraphicsContext* s_Instance;

    VkInstance m_VulkanInstance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT m_DebugMessenger;
    Shared<VulkanDebugUtils> m_DebugUtils = nullptr;
    Shared<VulkanDevice> m_Device = nullptr;
    Shared<VulkanSurface> m_Surface = nullptr;
    Shared<VulkanSwapchain> m_Swapchain = nullptr;
};

}
