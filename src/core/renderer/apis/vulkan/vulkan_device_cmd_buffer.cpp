#include "vulkan_device_cmd_buffer.h"

#include "vulkan_graphics_context.h"
#include "vulkan_device.h"

namespace Tabby {

VulkanDeviceCmdBuffer::VulkanDeviceCmdBuffer()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    QueueFamilyIndex queue_family_indices = device->GetPhysicalDevice()->GetQueueFamilyIndices();

    VkCommandPoolCreateInfo poolInfo {};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queue_family_indices.graphics.value();

    VK_CHECK_RESULT(vkCreateCommandPool(device->GetVkDevice(), &poolInfo, nullptr, &m_Pool));

    VkCommandBufferAllocateInfo allocInfo {};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = m_Pool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;

    VK_CHECK_RESULT(vkAllocateCommandBuffers(device->GetVkDevice(), &allocInfo, &m_Buffer));
}

VulkanDeviceCmdBuffer::~VulkanDeviceCmdBuffer()
{
}

void VulkanDeviceCmdBuffer::Destroy()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    if (m_Pool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(device->GetVkDevice(), m_Pool, nullptr);
        m_Pool = VK_NULL_HANDLE;
    }
}

void VulkanDeviceCmdBuffer::Begin()
{
    VkCommandBufferBeginInfo beginInfo {};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    VK_CHECK_RESULT(vkBeginCommandBuffer(m_Buffer, &beginInfo));
}

void VulkanDeviceCmdBuffer::End()
{
    VK_CHECK_RESULT(vkEndCommandBuffer(m_Buffer));
}

void VulkanDeviceCmdBuffer::Reset()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();
    VK_CHECK_RESULT(vkResetCommandPool(device->GetVkDevice(), m_Pool, 0));
}

void VulkanDeviceCmdBuffer::Execute(bool wait)
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    VkSubmitInfo submit_info = {};
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit_info.commandBufferCount = 1;
    submit_info.pCommandBuffers = &m_Buffer;

    VkQueue queue = device->GetGraphicsQueue();

    VkFence fence = VK_NULL_HANDLE;
    if (wait) {
        VkFenceCreateInfo fence_create_info = {};
        fence_create_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        vkCreateFence(device->GetVkDevice(), &fence_create_info, nullptr, &fence);
    }

    m_SubmissionMutex.lock();
    VK_CHECK_RESULT(vkQueueSubmit(queue, 1, &submit_info, fence));
    m_SubmissionMutex.unlock();

    if (wait) {
        vkWaitForFences(device->GetVkDevice(), 1, &fence, VK_TRUE, UINT64_MAX);
        vkDestroyFence(device->GetVkDevice(), fence, nullptr);
    }
}
}
