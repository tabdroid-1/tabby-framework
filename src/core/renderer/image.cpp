#include "renderer.h"

#include "apis/vulkan/vulkan_image.h"
#include "apis/gl33/gl_image.h"

namespace Tabby {

Shared<Image> Image::Create(const ImageSpecification& spec, const AssetHandle& id /* = UUID()*/)
{
    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return CreateShared<VulkanImage>(spec, id);
    case RendererConfig::API::OpenGL33:
        return CreateShared<GLImage>(spec, id);
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

Shared<ImageSampler> ImageSampler::Create(const ImageSamplerSpecification& spec)
{
    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return CreateShared<VulkanImageSampler>(spec);
    case RendererConfig::API::OpenGL33:
        return CreateShared<GLImageSampler>(spec);
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

}
