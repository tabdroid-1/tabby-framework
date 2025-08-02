#pragma once

#include "gl_common.h"

#include "core/renderer/device_buffer.h"

namespace Tabby {

class GLDeviceBuffer : public DeviceBuffer {
public:
    GLDeviceBuffer(const DeviceBufferSpecification& spec);
    GLDeviceBuffer(const DeviceBufferSpecification& spec, const void* data, uint64_t data_size);
    ~GLDeviceBuffer();

    void Destroy() override;

    DeviceBufferSpecification GetSpecification() const override { return m_Specification; }
    void* GetAdditionalData() const override { return m_Data; }

    void UploadData(uint64_t offset, const void* data, uint64_t data_size) override;

private:
    DeviceBufferSpecification m_Specification;

    uint32_t m_BufferID;
    void* m_Data; // VBOs, IBOs and other buffers can have different data: vertex count, index count;
};

}
