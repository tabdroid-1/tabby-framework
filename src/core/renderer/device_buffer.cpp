#include "renderer.h"

#include "apis/vulkan/vulkan_device_buffer.h"
#include "apis/gl33/gl_device_buffer.h"

namespace Tabby {

Shared<DeviceBuffer> DeviceBuffer::Create(const DeviceBufferSpecification& spec)
{
    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return CreateShared<VulkanDeviceBuffer>(spec);
    case RendererConfig::API::OpenGL33:
        return CreateShared<GLDeviceBuffer>(spec);
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

Shared<DeviceBuffer> DeviceBuffer::Create(const DeviceBufferSpecification& spec, const void* data, uint64_t data_size)
{
    switch (Renderer::GetConfig().api) {
    case RendererConfig::API::Vulkan:
        return CreateShared<VulkanDeviceBuffer>(spec, data, data_size);
    case RendererConfig::API::OpenGL33:
        return CreateShared<GLDeviceBuffer>(spec, data, data_size);
    case RendererConfig::API::OpenGLES3:
    case RendererConfig::API::Null:
        TB_CORE_ASSERT(false);
        return nullptr;
    }
}

}
