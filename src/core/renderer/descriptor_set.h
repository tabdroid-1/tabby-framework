#pragma once

#include "../foundation/types.h"
#include "device_buffer.h"
#include "image.h"

namespace Tabby {

enum class DescriptorBindingType : uint32_t {
    SAMPLED_IMAGE,
    STORAGE_IMAGE,
    UNIFORM_BUFFER,
    STORAGE_BUFFER
};

enum class DescriptorFlags : uint32_t {
    PARTIALLY_BOUND = BIT(0)
};

struct DescriptorBinding {
    uint32_t binding;
    DescriptorBindingType type;
    uint32_t array_count;
    BitMask flags;
};

struct DescriptorSetSpecification {
    std::vector<DescriptorBinding> bindings;
};

class DescriptorSet {
public:
    static Shared<DescriptorSet> Create(const DescriptorSetSpecification& spec);

    virtual void Destroy() = 0;

    virtual void Write(uint16_t binding, uint16_t array_element, Shared<Image> image, Shared<ImageSampler> sampler) = 0;
    virtual void Write(uint16_t binding, uint16_t array_element, Shared<DeviceBuffer> buffer, uint64_t size, uint64_t offset) = 0;
};

}
