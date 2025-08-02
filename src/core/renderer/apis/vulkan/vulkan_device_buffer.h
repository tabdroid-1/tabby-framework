#pragma once

#include "vulkan_common.h"

#include "core/renderer/device_buffer.h"
#include <vk_mem_alloc.h>

namespace Tabby {

constexpr VkIndexType ExtractIndexType(BitMask buffer_flags)
{
    if (buffer_flags & (uint64_t)DeviceBufferFlags::INDEX_TYPE_UINT16)
        return VK_INDEX_TYPE_UINT16;
    if (buffer_flags & (uint64_t)DeviceBufferFlags::INDEX_TYPE_UINT32)
        return VK_INDEX_TYPE_UINT32;

    return VK_INDEX_TYPE_MAX_ENUM;
}

class VulkanDeviceBuffer : public DeviceBuffer {
public:
    VulkanDeviceBuffer(const DeviceBufferSpecification& spec);
    VulkanDeviceBuffer(const DeviceBufferSpecification& spec, const void* data, uint64_t data_size);
    ~VulkanDeviceBuffer();

    void Destroy() override;

    VkBuffer GetVkBuffer() const { return m_Buffer; }

    DeviceBufferSpecification GetSpecification() const override { return m_Specification; }
    VmaAllocation GetVmaAllocation() const { return m_Allocation; }
    void* GetAdditionalData() const override { return m_Data; }

    void UploadData(uint64_t offset, const void* data, uint64_t data_size) override;

private:
    VkBuffer m_Buffer;
    VmaAllocation m_Allocation;

    DeviceBufferSpecification m_Specification;
    void* m_Data; // VBOs, IBOs and other buffers can have different data: vertex count, index count;
};

}
