#include "renderer.h"

#include "apis/vulkan/vulkan_pipeline.h"
#include "apis/gl33/gl_pipeline.h"

namespace Tabby {

Shared<Pipeline> Pipeline::Create(const PipelineSpecification& spec)
{
    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return CreateShared<VulkanPipeline>(spec);
    case RendererConfig::API::OpenGL33:
        return CreateShared<GLPipeline>(spec);
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

}
