#include "vulkan_device_buffer.h"
#include "vulkan_device_cmd_buffer.h"

#include "vulkan_memory_allocator.h"
#include "vulkan_graphics_context.h"

namespace Tabby {

VkBufferUsageFlags convertVk(DeviceBufferUsage usage)
{
    switch (usage) {
    case DeviceBufferUsage::VERTEX_BUFFER:
        return VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    case DeviceBufferUsage::INDEX_BUFFER:
        return VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    case DeviceBufferUsage::UNIFORM_BUFFER:
        return VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    case DeviceBufferUsage::STORAGE_BUFFER:
        return VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    case DeviceBufferUsage::STAGING_BUFFER:
        return VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    case DeviceBufferUsage::SHADER_DEVICE_ADDRESS:
        return VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    case DeviceBufferUsage::INDIRECT_PARAMS:
        return VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

VmaAllocationCreateFlags convertVk(DeviceBufferMemoryUsage usage)
{
    switch (usage) {
    case DeviceBufferMemoryUsage::READ_BACK:
        return VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
    case DeviceBufferMemoryUsage::COHERENT_WRITE:
        return VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    case DeviceBufferMemoryUsage::NO_HOST_ACCESS:
        return 0;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

VulkanDeviceBuffer::VulkanDeviceBuffer(const DeviceBufferSpecification& spec)
    : m_Buffer(VK_NULL_HANDLE)
    , m_Specification(spec)
    , m_Data(nullptr)
{
    VulkanMemoryAllocator* alloc = VulkanMemoryAllocator::Get();
    uint64_t vma_flags = convertVk(spec.memory_usage);

    VkBufferCreateInfo buffer_create_info = {};
    buffer_create_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_create_info.size = spec.size;
    buffer_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    buffer_create_info.usage = convertVk(spec.buffer_usage);

    if (m_Specification.memory_usage == DeviceBufferMemoryUsage::NO_HOST_ACCESS) {
        buffer_create_info.usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    }
    if (m_Specification.buffer_usage == DeviceBufferUsage::INDIRECT_PARAMS)
        m_Specification.buffer_usage = DeviceBufferUsage::SHADER_DEVICE_ADDRESS;

    m_Allocation = alloc->AllocateBuffer(&buffer_create_info, vma_flags, &m_Buffer);

    if (!m_Specification.name.empty())
        vmaSetAllocationName(alloc->GetVmaAllocator(), m_Allocation, m_Specification.name.c_str());

    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_BUFFER, (uint64_t)m_Buffer, spec.name);
}

VulkanDeviceBuffer::VulkanDeviceBuffer(const DeviceBufferSpecification& spec, const void* data, uint64_t data_size)
    : m_Buffer(VK_NULL_HANDLE)
    , m_Specification(spec)
    , m_Data(nullptr)
{
    VulkanMemoryAllocator* alloc = VulkanMemoryAllocator::Get();
    uint64_t vma_flags = convertVk(spec.memory_usage);

    VkBufferCreateInfo buffer_create_info = {};
    buffer_create_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_create_info.size = spec.size;
    buffer_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    buffer_create_info.usage = convertVk(spec.buffer_usage);

    if (m_Specification.memory_usage == DeviceBufferMemoryUsage::NO_HOST_ACCESS) {
        buffer_create_info.usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    }

    if (m_Specification.buffer_usage == DeviceBufferUsage::INDIRECT_PARAMS)
        m_Specification.buffer_usage = DeviceBufferUsage::SHADER_DEVICE_ADDRESS;

    m_Allocation = alloc->AllocateBuffer(&buffer_create_info, vma_flags, &m_Buffer);

    if (!m_Specification.name.empty())
        vmaSetAllocationName(alloc->GetVmaAllocator(), m_Allocation, m_Specification.name.c_str());

    this->UploadData(0, data, data_size);

    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_BUFFER, (uint64_t)m_Buffer, spec.name);
}

VulkanDeviceBuffer::~VulkanDeviceBuffer()
{
    Destroy();
}

void VulkanDeviceBuffer::Destroy()
{
    if (m_Buffer != VK_NULL_HANDLE) {
        VulkanMemoryAllocator* alloc = VulkanMemoryAllocator::Get();
        alloc->DestroyBuffer(&m_Buffer, &m_Allocation);
        m_Buffer = VK_NULL_HANDLE;
    }

    if (m_Data) {
        free(m_Data);
        m_Data = nullptr;
    }
}

void VulkanDeviceBuffer::UploadData(uint64_t offset, const void* data, uint64_t data_size)
{
    if (m_Specification.memory_usage == DeviceBufferMemoryUsage::NO_HOST_ACCESS) {
        Shared<VulkanDevice> device = VulkanGraphicsContext::Get()->GetDevice();

        DeviceBufferSpecification staging_buffer_spec = {};
        staging_buffer_spec.size = data_size;
        staging_buffer_spec.buffer_usage = DeviceBufferUsage::STAGING_BUFFER;
        staging_buffer_spec.memory_usage = DeviceBufferMemoryUsage::COHERENT_WRITE;

        VulkanDeviceBuffer staging_buffer(staging_buffer_spec, data, data_size);

        VkBufferCopy buffer_copy = {};
        buffer_copy.size = data_size;
        buffer_copy.srcOffset = 0;
        buffer_copy.dstOffset = 0;

        VulkanDeviceCmdBuffer cmd_buffer = device->AllocateTransientCmdBuffer();

        vkCmdCopyBuffer(cmd_buffer, staging_buffer.GetVkBuffer(), m_Buffer, 1, &buffer_copy);

        VkBufferMemoryBarrier buffer_memory_barrier = {};
        buffer_memory_barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        buffer_memory_barrier.buffer = m_Buffer;
        buffer_memory_barrier.offset = 0;
        buffer_memory_barrier.size = data_size;
        buffer_memory_barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        buffer_memory_barrier.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT;

        vkCmdPipelineBarrier(
            cmd_buffer,
            VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
            0,
            0,
            nullptr,
            1,
            &buffer_memory_barrier,
            0,
            nullptr);

        device->ExecuteTransientCmdBuffer(cmd_buffer);
    } else {
        VulkanMemoryAllocator* allocator = VulkanMemoryAllocator::Get();
        void* memory = allocator->MapMemory(m_Allocation);
        memcpy((byte*)memory + offset, data, data_size);
        allocator->UnmapMemory(m_Allocation);
        allocator->InvalidateAllocation(m_Allocation);
    }

    // Further data should only be set for non-staging buffers, since staging buffer will not be used in rendering at all
    if (m_Specification.flags & (uint64_t)DeviceBufferFlags::CREATE_STAGING_BUFFER)
        return;

    if (m_Specification.buffer_usage == DeviceBufferUsage::INDEX_BUFFER) {
        if (!m_Data)
            m_Data = new IndexBufferData;

        IndexBufferData* ibo_data = (IndexBufferData*)m_Data;
        uint8_t index_size = 0;
        if (m_Specification.flags & (uint64_t)DeviceBufferFlags::INDEX_TYPE_UINT16) {
            index_size = 2;
            ibo_data->index_type = IndexBufferData::IndexBufferType::UInt16;
        }
        if (m_Specification.flags & (uint64_t)DeviceBufferFlags::INDEX_TYPE_UINT32) {
            index_size = 4;
            ibo_data->index_type = IndexBufferData::IndexBufferType::UInt32;
        }

        TB_CORE_ASSERT_TAGGED(index_size, "Index size was not set. Unable to evaluate index count.");

        ibo_data->index_count = data_size / index_size;
    }
}

}
