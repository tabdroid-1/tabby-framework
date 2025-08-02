#include "gl_renderer_api.h"

#include "gl_pipeline.h"
#include "gl_render_pass.h"
#include "gl_device_buffer.h"
#include "gl_descriptor_set.h"
#include "gl_image.h"
#include "ui/gl_imgui_renderer.h"
#include "core/app/application.h"

#include <imgui.h>
#include "backends/imgui_impl_opengl3.h"

namespace Tabby {

GLRendererAPI::GLRendererAPI(const RendererConfig& config)
    : m_RendererConfig(config)
{
    m_RendererConfig.frames_in_flight = 1;
    auto main_window = Application::Get()->GetWindowManager()->GetWindow("main");

    m_GraphicsContext = CreateShared<GLGraphicsContext>(config);
}

GLRendererAPI::~GLRendererAPI()
{
}

bool GLRendererAPI::BeginFrame()
{
    return true;
}

void GLRendererAPI::EndFrame()
{
    auto main_window = Application::Get()->GetWindowManager()->GetWindow("main");
    SDL_GL_SwapWindow((SDL_Window*)main_window->GetSDLWindow());
}

void GLRendererAPI::BeginRender(Shared<RenderPass> render_pass, const std::vector<Shared<Image>> attachments, Vector4 clear_color, UIntVector3 render_area, IntVector2 offset)
{
    TB_CORE_ASSERT_TAGGED(!m_RenderPassActive, "Render pass already active.");
    TB_CORE_ASSERT_TAGGED(render_pass, "Provided render pass is null.");
    TB_CORE_ASSERT_TAGGED(render_pass->GetSpecification().attachments.size() == attachments.size(), "Render pass attachments count do not match provided attachments count.");

    const auto& render_pass_spec = render_pass->GetSpecification();

    bool has_color_attachment = false;
    bool has_depth_attachment = false;
    bool has_stencil_attachment = false;

    for (size_t i = 0; i < attachments.size(); ++i) {
        Shared<GLImage> gl_image = ShareAs<GLImage>(attachments[i]);
        const ImageSpecification& spec = gl_image->GetSpecification();

        if ((render_pass_spec.attachments[i].format != attachments[i]->GetSpecification().format)
            && (render_pass_spec.attachments[i].usage != attachments[i]->GetSpecification().usage)) {
        }

        TB_CORE_ASSERT_TAGGED((render_pass_spec.attachments[i].format == attachments[i]->GetSpecification().format)
                && (render_pass_spec.attachments[i].usage == attachments[i]->GetSpecification().usage),
            "Render pass's attachments do not match provided attachments.");

        if (spec.usage == ImageUsage::RENDER_TARGET) {
            has_color_attachment = true;
        } else if (spec.usage == ImageUsage::DEPTH_BUFFER) {
            if (IsStencilFormat(spec.format)) {
                has_stencil_attachment = true;
            }
            has_depth_attachment = true;
        }
    }

    if (has_color_attachment)
        glGenFramebuffers(1, &m_CurrentFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_CurrentFramebuffer);

    std::array<GLenum, 8> draw_buffers {};
    int color_attachment_index = 0;

    for (size_t i = 0; i < attachments.size(); ++i) {
        Shared<GLImage> gl_image = ShareAs<GLImage>(attachments[i]);
        const ImageSpecification& spec = gl_image->GetSpecification();

        if (spec.usage == ImageUsage::RENDER_TARGET) {
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + color_attachment_index, GL_TEXTURE_2D, gl_image->GetGLTextureID(), 0);
            draw_buffers[color_attachment_index] = GL_COLOR_ATTACHMENT0 + color_attachment_index;
            ++color_attachment_index;
        } else if (spec.usage == ImageUsage::DEPTH_BUFFER) {

            int attachment_type = GL_DEPTH_ATTACHMENT;

            if (IsStencilFormat(spec.format)) {
                attachment_type = GL_DEPTH_STENCIL_ATTACHMENT;
            }

            glFramebufferTexture2D(GL_FRAMEBUFFER, attachment_type, GL_TEXTURE_2D, gl_image->GetGLTextureID(), 0);
        }
    }

    if (has_color_attachment) {
        glDrawBuffers(color_attachment_index, draw_buffers.data());
    }

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    TB_CORE_ASSERT_TAGGED(status == GL_FRAMEBUFFER_COMPLETE, "Framebuffer is incomplete");

    glViewport(offset.x, offset.y, render_area.x, render_area.y);
    glScissor(offset.x, offset.y, render_area.x, render_area.y);

    GLbitfield clear_mask = 0;

    glClearColor(clear_color.r, clear_color.g, clear_color.b, clear_color.a);
    clear_mask |= GL_COLOR_BUFFER_BIT;

    if (has_depth_attachment) {
        glClearDepth(0.0f);
        clear_mask |= GL_DEPTH_BUFFER_BIT;
    }

    if (has_stencil_attachment) {
        glClearStencil(0.0f);
        clear_mask |= GL_STENCIL_BUFFER_BIT;
    }

    glEnable(GL_SCISSOR_TEST);
    glClear(clear_mask);

    m_CurrentRenderPassAttachments = attachments;

    m_RenderPassActive = true;
}

void GLRendererAPI::EndRender()
{
    TB_CORE_ASSERT_TAGGED(m_RenderPassActive, "No active render pass.");

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    m_CurrentRenderPassAttachments.clear();
    if (m_CurrentFramebuffer)
        glDeleteFramebuffers(1, &m_CurrentFramebuffer);
    m_CurrentFramebuffer = 0;

    m_RenderPassActive = false;
}

void GLRendererAPI::PushConstant(Shared<Pipeline> pipeline, void* data, uint32_t data_size)
{
}

void GLRendererAPI::BindSet(Shared<DescriptorSet> set, Shared<Pipeline> pipeline, uint8_t index)
{
}

void GLRendererAPI::BindBuffer(Shared<DeviceBuffer> buffer)
{
    TB_CORE_ASSERT_TAGGED(m_RenderPassActive, "There is currently no active render pass!");
    TB_CORE_ASSERT_TAGGED(buffer, "Buffer is null");
}

void GLRendererAPI::DrawIndexed(Shared<Pipeline> pipeline, uint64_t index_count, uint64_t first_index, uint64_t first_vertex, uint64_t instance_count /* = 1 */, uint64_t first_instance /* = 0 */)
{
    TB_CORE_ASSERT_TAGGED(m_RenderPassActive, "There is currently no active render pass!");
}

void GLRendererAPI::Draw(Shared<Pipeline> pipeline, uint64_t vertex_count, uint64_t first_vertex, uint64_t instance_count /* = 1 */, uint64_t first_instance /* = 0 */)
{
    TB_CORE_ASSERT_TAGGED(m_RenderPassActive, "There is currently no active render pass!");
}

void GLRendererAPI::WaitDevice()
{
}

void GLRendererAPI::RenderImGui()
{
    auto render_pass = GLImGuiRenderer::GetRenderPass();

    auto main_window = Application::Get()->GetWindowManager()->GetWindow("main");

    BeginRender(
        render_pass,
        {},
        { 0.0f, 0.0f, 0.0f, 1.0f },
        { main_window->GetWindowSizeInPixels(), 1 },
        { 0, 0 });

    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    ImGui_ImplOpenGL3_RenderDrawData(draw_data);
    EndRender();
}

void GLRendererAPI::UnregisterImageImGui(Shared<Image> image)
{
}

void GLRendererAPI::RenderImageImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip, uint32_t image_layer)
{
    Shared<GLImage> gl_image = ShareAs<GLImage>(image);
    ImGui::Image((ImTextureID)gl_image->GetGLTextureID(), { size.x, size.y }, { 0, (float)!flip }, { 1, (float)flip });
};

bool GLRendererAPI::RenderImageButtonImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip, uint32_t image_layer)
{
    Shared<GLImage> gl_image = ShareAs<GLImage>(image);
    return ImGui::ImageButton("", (ImTextureID)gl_image->GetGLTextureID(), { size.x, size.y }, { 0, (float)!flip }, { 1, (float)flip });
    return true;
}

}
