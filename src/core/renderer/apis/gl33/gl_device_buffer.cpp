#include "gl_device_buffer.h"

namespace Tabby {

int convertGL(DeviceBufferUsage usage)
{
    switch (usage) {
    case DeviceBufferUsage::VERTEX_BUFFER:
        return GL_ARRAY_BUFFER;
    case DeviceBufferUsage::INDEX_BUFFER:
        return GL_ARRAY_BUFFER;
    case DeviceBufferUsage::UNIFORM_BUFFER:
        return GL_UNIFORM_BUFFER;
    case DeviceBufferUsage::STORAGE_BUFFER:
        TB_CORE_ASSERT(false);
        return 0;
        // return GL_SHADER_STORAGE_BUFFER;
    case DeviceBufferUsage::STAGING_BUFFER:
        TB_CORE_ASSERT(false);
        return 0;
    case DeviceBufferUsage::SHADER_DEVICE_ADDRESS:
        TB_CORE_ASSERT(false);
        return 0;
    case DeviceBufferUsage::INDIRECT_PARAMS:
        TB_CORE_ASSERT(false);
        return 0;
        // return GL_DRAW_INDIRECT_BUFFER;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

int convertGL(DeviceBufferMemoryUsage usage)
{
    switch (usage) {
    case DeviceBufferMemoryUsage::READ_BACK:
        return GL_STATIC_READ;
    case DeviceBufferMemoryUsage::COHERENT_WRITE:
        return GL_DYNAMIC_DRAW;
    case DeviceBufferMemoryUsage::NO_HOST_ACCESS:
        return GL_STATIC_DRAW;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

GLDeviceBuffer::GLDeviceBuffer(const DeviceBufferSpecification& spec)
    : m_Specification(spec)
    , m_Data(nullptr)
{
    int target = convertGL(spec.buffer_usage);
    int usage_hint = convertGL(spec.memory_usage);

    glGenBuffers(1, &m_BufferID);
    glBindBuffer(target, m_BufferID);

    glBufferData(target, spec.size, nullptr, usage_hint);

    glBindBuffer(target, 0);
}

GLDeviceBuffer::GLDeviceBuffer(const DeviceBufferSpecification& spec, const void* data, uint64_t data_size)
    : m_Specification(spec)
    , m_BufferID(0)
    , m_Data(nullptr)
{

    int target = convertGL(spec.buffer_usage);
    int usage_hint = convertGL(spec.memory_usage);

    glGenBuffers(1, &m_BufferID);
    glBindBuffer(target, m_BufferID);

    glBufferData(target, spec.size, nullptr, usage_hint);

    if (data && data_size > 0)
        UploadData(0, data, data_size);

    glBindBuffer(target, 0);
}

GLDeviceBuffer::~GLDeviceBuffer()
{
}

void GLDeviceBuffer::Destroy()
{
    if (m_Data) {
        free(m_Data);
        m_Data = nullptr;
    }
}

void GLDeviceBuffer::UploadData(uint64_t offset, const void* data, uint64_t data_size)
{
    int target = convertGL(m_Specification.buffer_usage);

    glBindBuffer(target, m_BufferID);
    glBufferSubData(target, offset, data_size, data);
}

}
