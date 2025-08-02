#pragma once

#include "../foundation/types.h"
#include "renderer_api.h"
#include "descriptor_set.h"
#include "image.h"

namespace Tabby {

struct RendererConfig {
    enum class API {
        Null = 0,
        Vulkan = 1,
        OpenGL33 = 3,
        OpenGLES3 = 4
    };

    uint32_t frames_in_flight;
    API api = API::Vulkan;
    bool headless;
    bool vsync;
};

class Renderer {
public:
    static void Init(const RendererConfig& config);
    static void Shutdown();

    static const RendererConfig& GetConfig();
    static uint32_t GetCurrentFrameIndex();

    static bool BeginFrame();
    static void EndFrame();
    static void BeginRender(Shared<RenderPass> render_pass, const std::vector<Shared<Image>>& attachments, Vector4 clear_color, UIntVector3 render_area, IntVector2 offset = { 0, 0 });
    static void EndRender();

    static void PushConstant(Shared<Pipeline> pipeline, void* data, uint32_t data_size);
    static void BindSet(Shared<DescriptorSet> set, Shared<Pipeline> pipeline, uint8_t index);
    static void BindBuffer(Shared<DeviceBuffer> buffer);
    static void DrawIndexed(Shared<Pipeline> pipeline, uint64_t index_count, uint64_t first_index = 0, uint64_t first_vertex = 0, uint64_t instance_count = 1, uint64_t first_instance = 0);
    static void Draw(Shared<Pipeline> pipeline, uint64_t vertex_count, uint64_t first_vertex = 0, uint64_t instance_count = 1, uint64_t first_instance = 0);

    static void WaitDevice();

    static void RenderImGui();

    static void UnregisterImageImGui(Shared<Image> image);
    static void RenderImageImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip = false, uint32_t image_layer = 0);
    static bool RenderImageButtonImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip = false, uint32_t image_layer = 0);

    static const RendererAPI* GetRendererAPI() { return s_RendererAPI; }

private:
    inline static RendererAPI* s_RendererAPI;

    friend class Application;
};

}
