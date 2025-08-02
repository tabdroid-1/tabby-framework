#pragma once

#include "gl_common.h"

#include "core/renderer/descriptor_set.h"

namespace Tabby {

class GLDescriptorSet : public DescriptorSet {
public:
    GLDescriptorSet(const DescriptorSetSpecification& spec);
    ~GLDescriptorSet();

    void Destroy() override;

    void Write(uint16_t binding, uint16_t array_element, Shared<Image> image, Shared<ImageSampler> sampler) override;
    void Write(uint16_t binding, uint16_t array_element, Shared<DeviceBuffer> buffer, uint64_t size, uint64_t offset) override;

private:
    struct SamplerData {
        Shared<Image> image;
        Shared<ImageSampler> sampler;
    };

    struct UniformData {
        Shared<DeviceBuffer> buffer;
        uint64_t size;
        uint64_t offset;
    };

    struct UniformInfo {
        DescriptorBindingType type;
        std::vector<UniformData> datas;
    };

private:
    std::unordered_map<uint16_t, UniformInfo> m_UniformInfos;
    std::unordered_map<uint16_t, std::vector<SamplerData>> m_SamplerDatas;
};

}
