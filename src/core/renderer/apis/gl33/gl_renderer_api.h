#pragma once

#include "gl_common.h"
#include "core/foundation/types.h"
#include "gl_graphics_context.h"
#include "gl_device_buffer.h"
#include "core/renderer/device_buffer.h"
#include "core/renderer/renderer_api.h"
#include "core/renderer/render_pass.h"
#include "core/renderer/renderer.h"

namespace Tabby {

class GLRendererAPI : public RendererAPI {
public:
    GLRendererAPI(const RendererConfig& config);
    ~GLRendererAPI() override;

    const RendererConfig& GetConfig() const override { return m_RendererConfig; }
    uint32_t GetCurrentFrameIndex() const override { return 0; }

    bool BeginFrame() override;
    void EndFrame() override;

    void BeginRender(Shared<RenderPass> render_pass, const std::vector<Shared<Image>> attachments, Vector4 clear_color, UIntVector3 render_area, IntVector2 offset) override;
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

private:
    RendererConfig m_RendererConfig;
    std::vector<Shared<Image>> m_CurrentRenderPassAttachments;
    uint32_t m_CurrentFramebuffer;
    bool m_RenderPassActive = false;

    Shared<GLGraphicsContext> m_GraphicsContext;

    std::shared_mutex m_Mutex;
};

}
