#pragma once

#include "../foundation/types.h"

namespace Tabby {

enum class DeviceBufferFlags : BitMask {
    INDEX_TYPE_UINT16 = BIT(0),
    INDEX_TYPE_UINT32 = BIT(1),
    CREATE_STAGING_BUFFER = BIT(2), // TODO: remove
};

enum class DeviceBufferUsage : uint32_t {
    VERTEX_BUFFER,
    INDEX_BUFFER,
    UNIFORM_BUFFER,
    STORAGE_BUFFER,
    STAGING_BUFFER, // TODO: remove
    SHADER_DEVICE_ADDRESS, // TODO: remove?
    INDIRECT_PARAMS
};

enum class DeviceBufferMemoryUsage {
    READ_BACK,
    COHERENT_WRITE,
    NO_HOST_ACCESS
};

enum class DeviceBufferMemoryHeap {
    DEVICE, // buffer is allocated in VRAM
    HOST // buffer is allocated in system RAM
};

struct DeviceBufferSpecification {
    uint64_t size;
    BitMask flags;
    DeviceBufferUsage buffer_usage;
    DeviceBufferMemoryUsage memory_usage;
    DeviceBufferMemoryHeap heap;
    std::string name;
};

class DeviceBuffer {
public:
    static Shared<DeviceBuffer> Create(const DeviceBufferSpecification& spec);
    static Shared<DeviceBuffer> Create(const DeviceBufferSpecification& spec, const void* data, uint64_t data_size);

    virtual ~DeviceBuffer() { };

    virtual void Destroy() = 0;

    virtual DeviceBufferSpecification GetSpecification() const = 0;

    virtual void* GetAdditionalData() const = 0;

    virtual void UploadData(uint64_t offset, const void* data, uint64_t data_size) = 0;
};

struct IndexBufferData {

    enum class IndexBufferType : uint8_t {
        UInt16,
        UInt32
    };

    uint32_t index_count;
    IndexBufferType index_type;
};

}
