#pragma once

#include "../foundation/types.h"
#include "pipeline.h"
#include "device_buffer.h"
#include "descriptor_set.h"
#include "render_pass.h"

namespace Tabby {
struct RendererConfig;

class RendererAPI {
public:
    RendererAPI() { };
    virtual ~RendererAPI() { };

    virtual const RendererConfig& GetConfig() const = 0;
    virtual uint32_t GetCurrentFrameIndex() const = 0;

    virtual bool BeginFrame() = 0;
    virtual void EndFrame() = 0;

    virtual void BeginRender(Shared<RenderPass> render_pass, std::vector<Shared<Image>> attachments, Vector4 clear_color, UIntVector3 render_area, IntVector2 offset = { 0, 0 }) = 0;
    virtual void EndRender() = 0;

    virtual void PushConstant(Shared<Pipeline> pipeline, void* data, uint32_t data_size) = 0;
    virtual void BindSet(Shared<DescriptorSet> set, Shared<Pipeline> pipeline, uint8_t index) = 0;
    virtual void BindBuffer(Shared<DeviceBuffer> buffer) = 0;
    virtual void DrawIndexed(Shared<Pipeline> pipeline, uint64_t index_count, uint64_t first_index, uint64_t first_vertex, uint64_t instance_count = 1, uint64_t first_instance = 0) = 0;
    virtual void Draw(Shared<Pipeline> pipeline, uint64_t vertex_count, uint64_t first_vertex, uint64_t instance_count = 1, uint64_t first_instance = 0) = 0;

    virtual void WaitDevice() = 0;

    virtual void RenderImGui() = 0;

    virtual void UnregisterImageImGui(Shared<Image> image) = 0;
    virtual void RenderImageImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip = false, uint32_t image_layer = 0) = 0;
    virtual bool RenderImageButtonImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip = false, uint32_t image_layer = 0) = 0;
};

};
