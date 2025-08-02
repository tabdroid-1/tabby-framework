#pragma once

#include "core/renderer/ui/imgui_renderer.h"
#include "../gl_render_pass.h"

#include <imgui.h>

namespace Tabby {

class GLImGuiRenderer : public ImGuiRenderer {
public:
    GLImGuiRenderer();
    ~GLImGuiRenderer();

    void Launch(void* window_handle) override;
    void Destroy() override;

    void BeginFrame() override;
    void EndFrame() override;
    void OnRender() override;

    static Shared<GLRenderPass> GetRenderPass() { return s_Instance->m_ImGuiRenderPass; }

private:
    inline static GLImGuiRenderer* s_Instance = nullptr;
    ImFont* m_MainFont;
    Shared<GLRenderPass> m_ImGuiRenderPass;
};
}
