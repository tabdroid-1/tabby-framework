#pragma once

#include "../vulkan_render_pass.h"

#include "core/renderer/ui/imgui_renderer.h"

#include <imgui.h>

namespace Tabby {

class VulkanImGuiRenderer : public ImGuiRenderer {
public:
    VulkanImGuiRenderer();
    ~VulkanImGuiRenderer();

    void Launch(void* window_handle) override;
    void Destroy() override;

    void BeginFrame() override;
    void EndFrame() override;
    void OnRender() override;

    static Shared<VulkanRenderPass> GetRenderPass() { return s_Instance->m_ImGuiRenderPass; }

private:
    inline static VulkanImGuiRenderer* s_Instance = nullptr;
    ImFont* m_MainFont;
    Shared<VulkanRenderPass> m_ImGuiRenderPass;
};
}
