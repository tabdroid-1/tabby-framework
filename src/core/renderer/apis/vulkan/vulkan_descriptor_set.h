#pragma once

#include "vulkan_common.h"

#include "core/renderer/descriptor_set.h"

namespace Tabby {

class VulkanDescriptorSet : public DescriptorSet {
public:
    VulkanDescriptorSet(const DescriptorSetSpecification& spec);
    ~VulkanDescriptorSet();

    void Destroy() override;

    VkDescriptorSet GetVkDescriptorSet() const { return m_DescriptorSet; }
    VkDescriptorSetLayout GetVkDescriptorSetLayout() const { return m_Layout; }

    void Write(uint16_t binding, uint16_t array_element, Shared<Image> image, Shared<ImageSampler> sampler) override;
    void Write(uint16_t binding, uint16_t array_element, Shared<DeviceBuffer> buffer, uint64_t size, uint64_t offset) override;

private:
    VkDescriptorSet m_DescriptorSet;
    VkDescriptorSetLayout m_Layout;
};

}
