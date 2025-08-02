#include "renderer.h"

#include "image.h"

#include "apis/vulkan/vulkan_renderer_api.h"
#include "apis/gl33/gl_renderer_api.h"

namespace Tabby {

void Renderer::Init(const RendererConfig& config)
{

    switch (config.api) {
    case RendererConfig::API::Vulkan:
        s_RendererAPI = new VulkanRendererAPI(config);
        break;
    case RendererConfig::API::OpenGL33:
        s_RendererAPI = new GLRendererAPI(config);
        break;
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
    }
}

void Renderer::Shutdown()
{
    delete s_RendererAPI;
}

const RendererConfig& Renderer::GetConfig()
{
    return s_RendererAPI->GetConfig();
}

uint32_t Renderer::GetCurrentFrameIndex()
{
    return s_RendererAPI->GetCurrentFrameIndex();
}

bool Renderer::BeginFrame()
{
    return s_RendererAPI->BeginFrame();
}

void Renderer::EndFrame()
{
    s_RendererAPI->EndFrame();
}

void Renderer::BeginRender(Shared<RenderPass> render_pass, const std::vector<Shared<Image>>& attachments, Vector4 clear_color, UIntVector3 render_area, IntVector2 offset)
{
    TB_CORE_ASSERT_TAGGED(render_pass, "Render pass is null,");

    s_RendererAPI->BeginRender(render_pass, attachments, clear_color, render_area, offset);
}

void Renderer::EndRender()
{
    s_RendererAPI->EndRender();
}

void Renderer::PushConstant(Shared<Pipeline> pipeline, void* data, uint32_t data_size)
{
    TB_CORE_ASSERT_TAGGED(pipeline, "Pipeline is null,");

    if (!data)
        return;

    s_RendererAPI->PushConstant(pipeline, data, data_size);
}

void Renderer::BindSet(Shared<DescriptorSet> set, Shared<Pipeline> pipeline, uint8_t index)
{
    TB_CORE_ASSERT_TAGGED(set, "Descriptor set is null,");
    TB_CORE_ASSERT_TAGGED(pipeline, "Pipeline is null,");

    s_RendererAPI->BindSet(set, pipeline, index);
}

void Renderer::BindBuffer(Shared<DeviceBuffer> buffer)
{
    TB_CORE_ASSERT_TAGGED(buffer, "Buffer is null,");

    s_RendererAPI->BindBuffer(buffer);
}

void Renderer::DrawIndexed(Shared<Pipeline> pipeline, uint64_t index_count, uint64_t first_index /* = 0  */, uint64_t first_vertex, uint64_t instance_count /* = 1 */, uint64_t first_instance /* = 0 */)
{
    TB_CORE_ASSERT_TAGGED(pipeline, "Pipeline is null,");

    s_RendererAPI->DrawIndexed(pipeline, index_count, first_index, first_vertex, instance_count, first_instance);
}

void Renderer::Draw(Shared<Pipeline> pipeline, uint64_t vertex_count, uint64_t first_vertex /* = 0 */, uint64_t instance_count /* = 1 */, uint64_t first_instance /* = 0 */)
{
    TB_CORE_ASSERT_TAGGED(pipeline, "Pipeline is null,");

    s_RendererAPI->Draw(pipeline, vertex_count, first_vertex, instance_count, first_instance);
}

void Renderer::WaitDevice()
{
    s_RendererAPI->WaitDevice();
}

void Renderer::RenderImGui()
{
    s_RendererAPI->RenderImGui();
}

void Renderer::UnregisterImageImGui(Shared<Image> image)
{
    TB_CORE_ASSERT_TAGGED(image, "Image is null,");
    s_RendererAPI->UnregisterImageImGui(image);
}

void Renderer::RenderImageImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip, uint32_t image_layer)
{
    TB_CORE_ASSERT_TAGGED(image, "Image is null,");
    TB_CORE_ASSERT_TAGGED(sampler, "Image sampler is null,");
    s_RendererAPI->RenderImageImGui(image, sampler, size, flip, image_layer);
}

bool Renderer::RenderImageButtonImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip, uint32_t image_layer)
{
    TB_CORE_ASSERT_TAGGED(image, "Image is null,");
    TB_CORE_ASSERT_TAGGED(sampler, "Image sampler is null,");

    return s_RendererAPI->RenderImageButtonImGui(image, sampler, size, flip, image_layer);
}

}
