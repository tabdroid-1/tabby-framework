#pragma once

#include "core/renderer/pipeline.h"

#include "vulkan_common.h"

namespace Tabby {

class VulkanPipeline : public Pipeline {
public:
    VulkanPipeline(const PipelineSpecification& spec);
    ~VulkanPipeline();

    void Destroy() override;

    VkPipeline GetVkPipeline() const { return m_Pipeline; }
    VkPipelineLayout GetVkPipelineLayout() const { return m_PipelineLayout; }
    const PipelineSpecification& GetSpecification() const override { return m_Specification; }

private:
    void CreateGraphics();
    void CreateCompute();

private:
    PipelineSpecification m_Specification;

    VkPipeline m_Pipeline;
    VkPipelineLayout m_PipelineLayout;
};

}
