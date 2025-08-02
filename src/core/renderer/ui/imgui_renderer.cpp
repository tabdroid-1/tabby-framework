#include "core/renderer/renderer.h"

#include <misc/cpp/imgui_stdlib.cpp>

#include "imgui_renderer.h"

#include "core/renderer/apis/vulkan/ui/vulkan_imgui_renderer.h"
#include "core/renderer/apis/gl33/ui/gl_imgui_renderer.h"

namespace Tabby {

ImGuiRenderer* ImGuiRenderer::Create()
{

    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return new VulkanImGuiRenderer();
    case RendererConfig::API::OpenGL33:
        return new GLImGuiRenderer();
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

}
