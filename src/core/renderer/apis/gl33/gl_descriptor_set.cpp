#include "gl_descriptor_set.h"

#include "gl_renderer_api.h"

#include "gl_image.h"
#include "gl_device_buffer.h"

namespace Tabby {

DescriptorBindingType convert(const DeviceBufferUsage usage)
{
    switch (usage) {
    case DeviceBufferUsage::UNIFORM_BUFFER:
        return DescriptorBindingType::UNIFORM_BUFFER;
    case DeviceBufferUsage::STORAGE_BUFFER:
        return DescriptorBindingType::STORAGE_BUFFER;
    default:
        TB_CORE_ASSERT(false);
        return (DescriptorBindingType)0;
    };
}

GLDescriptorSet::GLDescriptorSet(const DescriptorSetSpecification& spec)
{

    std::unordered_set<uint16_t> binding_ids {};

    for (auto& binding : spec.bindings) {
        TB_CORE_ASSERT_TAGGED(binding.array_count > 0, "Array count can not be less than 1.");
        TB_CORE_ASSERT_TAGGED(!(binding.flags & (uint32_t)DescriptorFlags::PARTIALLY_BOUND), "Bindless textures not supported.");
        TB_CORE_ASSERT_TAGGED(binding_ids.find(binding.binding) == binding_ids.end(), "There can be only one of binding id in a set.");

        if (binding.type == DescriptorBindingType::SAMPLED_IMAGE) {
            m_SamplerDatas[binding.binding].resize(binding.array_count);

        } else {
            auto& uniform_info = m_UniformInfos[binding.binding];
            uniform_info.datas.resize(binding.array_count);
            uniform_info.type = binding.type;
        }
    }
}

GLDescriptorSet::~GLDescriptorSet()
{
    Destroy();
}

void GLDescriptorSet::Destroy()
{
}

void GLDescriptorSet::Write(uint16_t binding, uint16_t array_element, Shared<Image> image, Shared<ImageSampler> sampler)
{
    TB_CORE_ASSERT_TAGGED(m_SamplerDatas.find(binding) != m_SamplerDatas.end(), "No such binding for samplers.");
    TB_CORE_ASSERT_TAGGED(m_SamplerDatas[binding].size() > array_element, "Array element goes past array's bounds.");

    m_SamplerDatas[binding][array_element] = { image, sampler };
}

void GLDescriptorSet::Write(uint16_t binding, uint16_t array_element, Shared<DeviceBuffer> buffer, uint64_t size, uint64_t offset)
{
    TB_CORE_ASSERT_TAGGED(m_UniformInfos.find(binding) != m_UniformInfos.end(), "No such binding for buffers.");

    TB_CORE_ASSERT_TAGGED(m_UniformInfos[binding].datas.size() > array_element, "Array element goes past array's bounds.");
    TB_CORE_ASSERT_TAGGED(m_UniformInfos[binding].type == convert(buffer->GetSpecification().buffer_usage), "Buffer is not compatible with this binding.");

    auto& uniform_data = m_UniformInfos[binding].datas[array_element];

    uniform_data.buffer = buffer;
    uniform_data.offset = offset;
    uniform_data.size = size;
}

}
