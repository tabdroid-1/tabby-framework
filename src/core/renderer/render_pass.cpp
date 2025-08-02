#include "apis/vulkan/vulkan_render_pass.h"
#include "apis/gl33/gl_render_pass.h"

#include "renderer.h"

namespace Tabby {

Shared<RenderPass> RenderPass::Create(const RenderPassSpecification& spec)
{
    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return CreateShared<VulkanRenderPass>(spec);
    case RendererConfig::API::OpenGL33:
        return CreateShared<GLRenderPass>(spec);
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

}
