#pragma once

#include "asset/asset_base.h"

namespace Tabby {

// =======
//  Image
// =======

enum class ImageUsage : uint8_t {
    TEXTURE,
    TEXTURE_CUBEMAP,
    RENDER_TARGET,
    DEPTH_BUFFER
};

enum class ImageFormat : uint8_t {
    R8_UNORM,
    RGB8_UNORM,
    RGBA8_UNORM,
    BGR8_UNORM,
    BGRA8_UNORM,
    R16_UNORM,
    RGB16_UNORM,
    RGBA16_UNORM,

    R8_SNORM,
    RGB8_SNORM,
    RGBA8_SNORM,
    R16_SNORM,
    RGB16_SNORM,
    RGBA16_SNORM,

    R16_FLOAT,
    RGB16_FLOAT,
    RGBA16_FLOAT,
    R32_FLOAT,
    RGB32_FLOAT,
    RGBA32_FLOAT,

    R8_UINT,
    RGB8_UINT,
    RGBA8_UINT,
    R16_UINT,
    RGB16_UINT,
    RGBA16_UINT,
    R32_UINT,
    RGB32_UINT,
    RGBA32_UINT,

    R8_INT,
    RGB8_INT,
    RGBA8_INT,
    R16_INT,
    RGB16_INT,
    RGBA16_INT,
    R32_INT,
    RGB32_INT,
    RGBA32_INT,

    RGB8_SRGB,
    RGBA8_SRGB,
    BGR8_SRGB,
    BGRA8_SRGB,

    D16_UNORM,
    D32_FLOAT,
    D24_UNORM_S8_UINT,
    D32_FLOAT_S8_UINT,

};

enum class ImageType : uint8_t {
    TYPE_1D,
    TYPE_2D,
    TYPE_3D,
};

constexpr uint32_t GetFormatSize(const ImageFormat& format)
{
    switch (format) {
    case ImageFormat::R8_UNORM:
    case ImageFormat::R8_SNORM:
    case ImageFormat::R8_UINT:
    case ImageFormat::R8_INT:
        return 1;

    case ImageFormat::RGB8_UNORM:
    case ImageFormat::RGB8_SNORM:
    case ImageFormat::RGB8_UINT:
    case ImageFormat::RGB8_INT:
    case ImageFormat::RGB8_SRGB:
    case ImageFormat::BGR8_UNORM:
    case ImageFormat::BGR8_SRGB:
        return 3;

    case ImageFormat::RGBA8_UNORM:
    case ImageFormat::RGBA8_SNORM:
    case ImageFormat::RGBA8_UINT:
    case ImageFormat::RGBA8_INT:
    case ImageFormat::RGBA8_SRGB:
    case ImageFormat::BGRA8_UNORM:
    case ImageFormat::BGRA8_SRGB:
        return 4;

    case ImageFormat::R16_UNORM:
    case ImageFormat::R16_SNORM:
    case ImageFormat::R16_FLOAT:
    case ImageFormat::R16_UINT:
    case ImageFormat::R16_INT:
        return 2;

    case ImageFormat::RGB16_UNORM:
    case ImageFormat::RGB16_SNORM:
    case ImageFormat::RGB16_FLOAT:
    case ImageFormat::RGB16_UINT:
    case ImageFormat::RGB16_INT:
        return 6;

    case ImageFormat::RGBA16_UNORM:
    case ImageFormat::RGBA16_SNORM:
    case ImageFormat::RGBA16_FLOAT:
    case ImageFormat::RGBA16_UINT:
    case ImageFormat::RGBA16_INT:
        return 8;

    case ImageFormat::R32_FLOAT:
    case ImageFormat::R32_UINT:
    case ImageFormat::R32_INT:
        return 4;

    case ImageFormat::RGB32_FLOAT:
    case ImageFormat::RGB32_UINT:
    case ImageFormat::RGB32_INT:
        return 12;

    case ImageFormat::RGBA32_FLOAT:
    case ImageFormat::RGBA32_UINT:
    case ImageFormat::RGBA32_INT:
        return 16;

    case ImageFormat::D16_UNORM:
        return 2;
    case ImageFormat::D32_FLOAT:
        return 4;
    case ImageFormat::D24_UNORM_S8_UINT:
        return 4;
    case ImageFormat::D32_FLOAT_S8_UINT:
        return 5;

    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

constexpr bool IsDepthFormat(const ImageFormat& format)
{
    switch (format) {
    case ImageFormat::D16_UNORM:
    case ImageFormat::D32_FLOAT:
    case ImageFormat::D24_UNORM_S8_UINT:
    case ImageFormat::D32_FLOAT_S8_UINT:
        return true;

    default:
        return false;
    }
}

constexpr bool IsStencilFormat(const ImageFormat& format)
{
    switch (format) {
    case ImageFormat::D24_UNORM_S8_UINT:
    case ImageFormat::D32_FLOAT_S8_UINT:
        return true;

    default:
        return false;
    }
}

struct ImageSpecification {
    std::string name;
    UIntVector3 extent = { 0, 0, 0 };
    std::vector<byte> pixels;
    std::filesystem::path path;
    ImageFormat format = ImageFormat::RGBA8_UNORM;
    ImageUsage usage = ImageUsage::TEXTURE;
    ImageType type = ImageType::TYPE_2D;
    uint8_t array_layers = 1;
    uint8_t mip_levels = 1;
    bool generate_mips = true;

    static ImageSpecification Default()
    {
        ImageSpecification spec;
        spec.extent = { 0, 0, 0 };
        spec.format = ImageFormat::RGBA8_UNORM;
        spec.usage = ImageUsage::TEXTURE;
        spec.type = ImageType::TYPE_2D;
        spec.mip_levels = 1;
        spec.array_layers = 1;

        return spec;
    };
};

class Image : public AssetBase {
public:
    static Shared<Image> Create(const ImageSpecification& spec, const AssetHandle& id = AssetHandle());

    virtual ~Image() { }

    virtual void Destroy() = 0;

    virtual const ImageSpecification& GetSpecification() const = 0;

protected:
    Image(AssetHandle handle)
    {
        Handle = handle;
        Type = TABBY_ASSET_TYPE_IMAGE;
    };
};

// ===============
//	Image sampler
// ===============
enum class SamplerFilteringMode : uint32_t {
    NEAREST,
    LINEAR
};

enum class SamplerAddressMode : uint32_t {
    REPEAT,
    MIRRORED_REPEAT,
    CLAMP,
    CLAMP_BORDER
};

struct ImageSamplerSpecification {
    SamplerFilteringMode min_filtering_mode;
    SamplerFilteringMode mag_filtering_mode;
    SamplerFilteringMode mipmap_filtering_mode;
    SamplerAddressMode address_mode;
    float min_lod;
    float max_lod;
    float lod_bias;
    uint8_t anisotropic_filtering_level;
};

class ImageSampler {
public:
    static Shared<ImageSampler> Create(const ImageSamplerSpecification& spec);

    virtual void Destroy() = 0;

    virtual const ImageSamplerSpecification& GetSpecification() const = 0;
};

}
