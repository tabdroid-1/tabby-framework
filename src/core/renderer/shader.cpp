#include "shader.h"
#include "renderer.h"

#include "apis/vulkan/vulkan_shader.h"
#include "apis/gl33/gl_shader.h"

namespace Tabby {

Shared<Shader> Shader::Create(std::map<ShaderStage, std::vector<uint32_t>> binaries, const std::string& path, const AssetHandle& id)
{
    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return CreateShared<VulkanShader>(binaries, path, id);
    case RendererConfig::API::OpenGL33:
        return CreateShared<GLShader>(binaries, path, id);
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

}
