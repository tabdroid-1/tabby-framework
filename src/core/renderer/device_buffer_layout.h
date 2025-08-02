#pragma once

#include "shader.h"

namespace Tabby {

struct DeviceBufferLayoutElement {
    std::string name;
    DeviceDataType format;
    uint32_t size = 0;
    uint32_t offset = 0;

    DeviceBufferLayoutElement(const std::string& in_name, DeviceDataType format)
        : name(in_name)
        , format(format)
    {
    }

    DeviceBufferLayoutElement(DeviceBufferLayoutElement& other)
    {
        name = other.name;
        format = other.format;
        size = other.size;
        offset = other.offset;
    }

    DeviceBufferLayoutElement(const DeviceBufferLayoutElement& other)
    {
        name = other.name;
        format = other.format;
        size = other.size;
        offset = other.offset;
    }

    bool operator==(const DeviceBufferLayoutElement& other) const
    {
        bool result = true;
        result &= format == other.format;
        result &= size == other.size;
        result &= offset == other.offset;

        return result;
    }
};

class DeviceBufferLayout {
public:
    DeviceBufferLayout() { }
    DeviceBufferLayout(const std::vector<DeviceBufferLayoutElement>& list)
        : m_Elements(list)
    {
        for (auto& element : m_Elements) {
            uint32_t datasize = DeviceDataTypeSize(element.format);
            element.offset = m_Stride;
            element.size = datasize;
            m_Stride += datasize;
        }
    };

    DeviceBufferLayout(DeviceBufferLayout& other)
    {
        m_Stride = other.m_Stride;
        m_Elements = other.m_Elements;
    }

    DeviceBufferLayout(const DeviceBufferLayout& other)
    {
        m_Stride = other.m_Stride;
        m_Elements = other.m_Elements;
    }

    uint32_t GetStride() const { return m_Stride; }
    const std::vector<DeviceBufferLayoutElement>& GetElements() const { return m_Elements; }
    std::vector<DeviceBufferLayoutElement>::iterator begin() { return m_Elements.begin(); }
    std::vector<DeviceBufferLayoutElement>::iterator end() { return m_Elements.end(); }
    std::vector<DeviceBufferLayoutElement>::const_iterator begin() const { return m_Elements.begin(); }
    std::vector<DeviceBufferLayoutElement>::const_iterator end() const { return m_Elements.end(); }

private:
    std::vector<DeviceBufferLayoutElement> m_Elements;
    uint32_t m_Stride = 0;
};
}
