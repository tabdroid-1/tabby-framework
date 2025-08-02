#pragma once

#include "vulkan_common.h"
#include "core/renderer/render_pass.h"

namespace Tabby {

class VulkanRenderPass : public RenderPass {
public:
    VulkanRenderPass(const RenderPassSpecification& spec);
    ~VulkanRenderPass();

    VkRenderPass GetVkRenderPass() { return m_RenderPass; }

    void Destroy() override;

    const RenderPassSpecification& GetSpecification() const override { return m_Specification; }

private:
    RenderPassSpecification m_Specification;

    VkRenderPass m_RenderPass;
};

}
