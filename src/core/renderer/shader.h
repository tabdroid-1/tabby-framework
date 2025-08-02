#pragma once

#include "asset/asset_base.h"

namespace Tabby {

enum class DeviceDataType : uint32_t {
    INT,
    INT2,
    INT3,
    INT4,
    FLOAT,
    FLOAT2,
    FLOAT3,
    FLOAT4,
    IMAT3,
    IMAT4,
    MAT3,
    MAT4
};

constexpr uint32_t DeviceDataTypeSize(const DeviceDataType& type)
{
    switch (type) {
    case DeviceDataType::INT:
        return 4;
    case DeviceDataType::INT2:
        return 4 * 2;
    case DeviceDataType::INT3:
        return 4 * 3;
    case DeviceDataType::INT4:
        return 4 * 4;
    case DeviceDataType::FLOAT:
        return 4;
    case DeviceDataType::FLOAT2:
        return 4 * 2;
    case DeviceDataType::FLOAT3:
        return 4 * 3;
    case DeviceDataType::FLOAT4:
        return 4 * 4;
    case DeviceDataType::IMAT3:
        return 4 * 3 * 3;
    case DeviceDataType::IMAT4:
        return 4 * 4 * 4;
    case DeviceDataType::MAT3:
        return 4 * 3 * 3;
    case DeviceDataType::MAT4:
        return 4 * 4 * 4;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

enum class ShaderStage : uint8_t {
    VERTEX,
    TASK,
    MESH,
    FRAGMENT,
    COMPUTE,
    UNKNOWN
};

class Shader {
public:
    static Shared<Shader> Create(std::map<ShaderStage, std::vector<uint32_t>> binaries, const std::string& path, const AssetHandle& id = AssetHandle());
    virtual ~Shader() { };
    virtual void Destroy() = 0;

    AssetHandle GetHandle() const { return m_Handle; }

    bool operator==(Shared<Shader> other) { return m_Handle == other->m_Handle; }

protected:
    AssetHandle m_Handle;
};

namespace Utils {
    inline constexpr const char* ShaderStageToString(const ShaderStage& stage)
    {
        switch (stage) {
        case ShaderStage::VERTEX:
            return "vertex";
        case ShaderStage::FRAGMENT:
            return "fragment";
        case ShaderStage::COMPUTE:
            return "compute";
        case ShaderStage::TASK:
            return "task";
        case ShaderStage::MESH:
            return "mesh";
        case ShaderStage::UNKNOWN:
            return "unknown";
        default:
            TB_CORE_ASSERT(false);
            return "unknown";
        }
    }

}

}
