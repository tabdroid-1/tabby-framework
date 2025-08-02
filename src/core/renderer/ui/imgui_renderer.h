#pragma once

#include "core/foundation/types.h"

#include <imgui.h>

namespace Tabby {

class Image;
class RenderPass;
class ImageSampler;

class ImGuiRenderer {
public:
    static ImGuiRenderer* Create();

    virtual ~ImGuiRenderer() { }

    virtual void Launch(void* window_handle) = 0;
    virtual void Destroy() = 0;

    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void OnRender() = 0;
};

}
