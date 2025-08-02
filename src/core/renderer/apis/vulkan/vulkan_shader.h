#pragma once

#include "vulkan_common.h"
#include "core/renderer/shader.h"

namespace Tabby {

class VulkanShader : public Shader {
public:
    VulkanShader(std::map<ShaderStage, std::vector<uint32_t>> binaries, std::filesystem::path path, const AssetHandle& id);
    ~VulkanShader();

    std::vector<VkPipelineShaderStageCreateInfo> GetCreateInfos() const { return m_StageCreateInfos; }
    std::vector<VkDescriptorSetLayout> GetLayouts() const { return m_SetLayouts; }
    std::vector<VkPushConstantRange> GetRanges() const { return m_Ranges; }
    void Destroy() override;

private:
    std::vector<VkPipelineShaderStageCreateInfo> m_StageCreateInfos;
    std::vector<VkDescriptorSetLayout> m_SetLayouts;
    std::vector<VkPushConstantRange> m_Ranges;
    std::filesystem::path m_Path;
};

}
