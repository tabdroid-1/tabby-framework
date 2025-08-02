#include "renderer.h"

#include "apis/vulkan/vulkan_descriptor_set.h"
#include "apis/gl33/gl_descriptor_set.h"

namespace Tabby {

Shared<DescriptorSet> DescriptorSet::Create(const DescriptorSetSpecification& spec)
{
    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return CreateShared<VulkanDescriptorSet>(spec);
    case RendererConfig::API::OpenGL33:
        return CreateShared<GLDescriptorSet>(spec);
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

}
