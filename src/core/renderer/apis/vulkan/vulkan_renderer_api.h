#pragma once

#include "vulkan_common.h"
#include "core/foundation/types.h"
#include "vulkan_graphics_context.h"
#include "vulkan_device_buffer.h"
#include "core/renderer/device_buffer.h"
#include "core/renderer/renderer_api.h"
#include "core/renderer/render_pass.h"
#include "core/renderer/renderer.h"

namespace Tabby {

class VulkanRendererAPI : public RendererAPI {
public:
    VulkanRendererAPI(const RendererConfig& config);
    ~VulkanRendererAPI() override;

    const RendererConfig& GetConfig() const override { return m_RendererConfig; }
    uint32_t GetCurrentFrameIndex() const override { return m_Swapchain->GetCurrentFrameIndex(); }

    bool BeginFrame() override;
    void EndFrame() override;

    void BeginRender(Shared<RenderPass> render_pass, std::vector<Shared<Image>> attachments, Vector4 clear_color, UIntVector3 render_area, IntVector2 offset) override;
    void EndRender() override;

    void PushConstant(Shared<Pipeline> pipeline, void* data, uint32_t data_size) override;
    void BindSet(Shared<DescriptorSet> set, Shared<Pipeline> pipeline, uint8_t index) override;
    void BindBuffer(Shared<DeviceBuffer> buffer) override;
    void DrawIndexed(Shared<Pipeline> pipeline, uint64_t index_count, uint64_t first_index, uint64_t first_vertex, uint64_t instance_count = 1, uint64_t first_instance = 0) override;
    void Draw(Shared<Pipeline> pipeline, uint64_t vertex_count, uint64_t first_vertex, uint64_t instance_count = 1, uint64_t first_instance = 0) override;

    void WaitDevice() override;

    void RenderImGui() override;

    void UnregisterImageImGui(Shared<Image> image) override;
    void RenderImageImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip = false, uint32_t image_layer = 0) override;
    bool RenderImageButtonImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip = false, uint32_t image_layer = 0) override;

    void ExecuteCurrentCommands();

    static std::vector<VkDescriptorSet> AllocateDescriptorSets(VkDescriptorSetLayout layout, uint32_t count);
    static void FreeDescriptorSets(std::vector<VkDescriptorSet> sets);

private:
    using FrameBuffers = std::vector<VkFramebuffer>;

private:
    RendererConfig m_RendererConfig;
    std::vector<Shared<Image>> m_CurrentRenderPassAttachments;
    std::vector<FrameBuffers> m_FrameBufferPerFlight;
    bool m_RenderPassActive = false;
    bool m_SkipFrame = false;

    Shared<VulkanGraphicsContext> m_GraphicsContext;
    Shared<VulkanDevice> m_Device;
    Shared<VulkanSwapchain> m_Swapchain;

    std::vector<Shared<VulkanDeviceCmdBuffer>> m_CmdBuffers;
    Shared<VulkanDeviceCmdBuffer> m_CurrentCmdBuffer;

    Shared<VulkanDeviceBuffer> m_BoundVertexBuffer = nullptr;
    Shared<VulkanDeviceBuffer> m_BoundIndexBuffer = nullptr;

    std::shared_mutex m_Mutex;

    inline static VkDescriptorPool s_DescriptorPool = VK_NULL_HANDLE;
};

}
