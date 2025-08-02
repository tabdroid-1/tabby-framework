#pragma once

#include "gl_common.h"

#include "core/renderer/image.h"

namespace Tabby {

constexpr int convertGLInternalFormat(const ImageFormat& type)
{
    switch (type) {
    case ImageFormat::R8_UNORM:
        return GL_R8;
    case ImageFormat::RGB8_UNORM:
        return GL_RGB8;
    case ImageFormat::RGBA8_UNORM:
        return GL_RGBA8;
    case ImageFormat::BGR8_UNORM:
        return GL_RGB8;
    case ImageFormat::BGRA8_UNORM:
        return GL_RGBA8;
    case ImageFormat::R16_UNORM:
        return GL_R16;
    case ImageFormat::RGB16_UNORM:
        return GL_RGB16;
    case ImageFormat::RGBA16_UNORM:
        return GL_RGBA16;

    case ImageFormat::R8_SNORM:
        return GL_R8_SNORM;
    case ImageFormat::RGB8_SNORM:
        return GL_RGB8_SNORM;
    case ImageFormat::RGBA8_SNORM:
        return GL_RGBA8_SNORM;
    case ImageFormat::R16_SNORM:
        return GL_R16_SNORM;
    case ImageFormat::RGB16_SNORM:
        return GL_RGB16_SNORM;
    case ImageFormat::RGBA16_SNORM:
        return GL_RGBA16_SNORM;

    case ImageFormat::R16_FLOAT:
        return GL_R16F;
    case ImageFormat::RGB16_FLOAT:
        return GL_RGB16F;
    case ImageFormat::RGBA16_FLOAT:
        return GL_RGBA16F;
    case ImageFormat::R32_FLOAT:
        return GL_R32F;
    case ImageFormat::RGB32_FLOAT:
        return GL_RGB32F;
    case ImageFormat::RGBA32_FLOAT:
        return GL_RGBA32F;

    case ImageFormat::R8_UINT:
        return GL_R8UI;
    case ImageFormat::RGB8_UINT:
        return GL_RGB8UI;
    case ImageFormat::RGBA8_UINT:
        return GL_RGBA8UI;
    case ImageFormat::R16_UINT:
        return GL_R16UI;
    case ImageFormat::RGB16_UINT:
        return GL_RGB16UI;
    case ImageFormat::RGBA16_UINT:
        return GL_RGBA16UI;
    case ImageFormat::R32_UINT:
        return GL_R32UI;
    case ImageFormat::RGB32_UINT:
        return GL_RGB32UI;
    case ImageFormat::RGBA32_UINT:
        return GL_RGBA32UI;

    case ImageFormat::R8_INT:
        return GL_R8I;
    case ImageFormat::RGB8_INT:
        return GL_RGB8I;
    case ImageFormat::RGBA8_INT:
        return GL_RGBA8I;
    case ImageFormat::R16_INT:
        return GL_R16I;
    case ImageFormat::RGB16_INT:
        return GL_RGB16I;
    case ImageFormat::RGBA16_INT:
        return GL_RGBA16I;
    case ImageFormat::R32_INT:
        return GL_R32I;
    case ImageFormat::RGB32_INT:
        return GL_RGB32I;
    case ImageFormat::RGBA32_INT:
        return GL_RGBA32I;

    case ImageFormat::RGB8_SRGB:
        return GL_SRGB8;
    case ImageFormat::RGBA8_SRGB:
        return GL_SRGB8_ALPHA8;
    case ImageFormat::BGR8_SRGB:
        return GL_SRGB8;
    case ImageFormat::BGRA8_SRGB:
        return GL_SRGB8_ALPHA8;

    case ImageFormat::D16_UNORM:
        return GL_DEPTH_COMPONENT16;
    case ImageFormat::D32_FLOAT:
        return GL_DEPTH_COMPONENT32F;
    case ImageFormat::D24_UNORM_S8_UINT:
        return GL_DEPTH24_STENCIL8;
    case ImageFormat::D32_FLOAT_S8_UINT:
        return GL_DEPTH32F_STENCIL8;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

constexpr int convertGLFormat(const ImageFormat& type)
{
    switch (type) {
    case ImageFormat::R8_UNORM:
        return GL_RED;
    case ImageFormat::RGB8_UNORM:
        return GL_RGB;
    case ImageFormat::RGBA8_UNORM:
        return GL_RGBA;
    case ImageFormat::BGR8_UNORM:
        return GL_BGR;
    case ImageFormat::BGRA8_UNORM:
        return GL_BGRA;
    case ImageFormat::R16_UNORM:
        return GL_RED;
    case ImageFormat::RGB16_UNORM:
        return GL_RGB;
    case ImageFormat::RGBA16_UNORM:
        return GL_RGBA;

    case ImageFormat::R8_SNORM:
        return GL_RED;
    case ImageFormat::RGB8_SNORM:
        return GL_RGB;
    case ImageFormat::RGBA8_SNORM:
        return GL_RGBA;
    case ImageFormat::R16_SNORM:
        return GL_RED;
    case ImageFormat::RGB16_SNORM:
        return GL_RGB;
    case ImageFormat::RGBA16_SNORM:
        return GL_RGBA;

    case ImageFormat::R16_FLOAT:
        return GL_RED;
    case ImageFormat::RGB16_FLOAT:
        return GL_RGB;
    case ImageFormat::RGBA16_FLOAT:
        return GL_RGBA;
    case ImageFormat::R32_FLOAT:
        return GL_RED;
    case ImageFormat::RGB32_FLOAT:
        return GL_RGB;
    case ImageFormat::RGBA32_FLOAT:
        return GL_RGBA;

    case ImageFormat::R8_UINT:
        return GL_RED_INTEGER;
    case ImageFormat::RGB8_UINT:
        return GL_RGB_INTEGER;
    case ImageFormat::RGBA8_UINT:
        return GL_RGBA_INTEGER;
    case ImageFormat::R16_UINT:
        return GL_RED_INTEGER;
    case ImageFormat::RGB16_UINT:
        return GL_RGB_INTEGER;
    case ImageFormat::RGBA16_UINT:
        return GL_RGBA_INTEGER;
    case ImageFormat::R32_UINT:
        return GL_RED_INTEGER;
    case ImageFormat::RGB32_UINT:
        return GL_RGB_INTEGER;
    case ImageFormat::RGBA32_UINT:
        return GL_RGBA_INTEGER;

    case ImageFormat::R8_INT:
        return GL_RED_INTEGER;
    case ImageFormat::RGB8_INT:
        return GL_RGB_INTEGER;
    case ImageFormat::RGBA8_INT:
        return GL_RGBA_INTEGER;
    case ImageFormat::R16_INT:
        return GL_RED_INTEGER;
    case ImageFormat::RGB16_INT:
        return GL_RGB_INTEGER;
    case ImageFormat::RGBA16_INT:
        return GL_RGBA_INTEGER;
    case ImageFormat::R32_INT:
        return GL_RED_INTEGER;
    case ImageFormat::RGB32_INT:
        return GL_RGB_INTEGER;
    case ImageFormat::RGBA32_INT:
        return GL_RGBA_INTEGER;

    case ImageFormat::RGB8_SRGB:
        return GL_RGB;
    case ImageFormat::RGBA8_SRGB:
        return GL_RGBA;
    case ImageFormat::BGR8_SRGB:
        return GL_BGR;
    case ImageFormat::BGRA8_SRGB:
        return GL_BGRA;

    case ImageFormat::D16_UNORM:
        return GL_DEPTH_COMPONENT;
    case ImageFormat::D32_FLOAT:
        return GL_DEPTH_COMPONENT;
    case ImageFormat::D24_UNORM_S8_UINT:
        return GL_DEPTH_STENCIL;
    case ImageFormat::D32_FLOAT_S8_UINT:
        return GL_DEPTH_STENCIL;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

constexpr int convertGLFormatType(const ImageFormat& type)
{
    switch (type) {
    case ImageFormat::R8_UNORM:
    case ImageFormat::RGB8_UNORM:
    case ImageFormat::RGBA8_UNORM:
    case ImageFormat::BGR8_UNORM:
    case ImageFormat::BGRA8_UNORM:
        return GL_UNSIGNED_BYTE;
    case ImageFormat::R16_UNORM:
    case ImageFormat::RGB16_UNORM:
    case ImageFormat::RGBA16_UNORM:
        return GL_UNSIGNED_SHORT;

    case ImageFormat::R8_SNORM:
    case ImageFormat::RGB8_SNORM:
    case ImageFormat::RGBA8_SNORM:
        return GL_BYTE;
    case ImageFormat::R16_SNORM:
    case ImageFormat::RGB16_SNORM:
    case ImageFormat::RGBA16_SNORM:
        return GL_SHORT;

    case ImageFormat::R16_FLOAT:
    case ImageFormat::RGB16_FLOAT:
    case ImageFormat::RGBA16_FLOAT:
        return GL_HALF_FLOAT;
    case ImageFormat::R32_FLOAT:
    case ImageFormat::RGB32_FLOAT:
    case ImageFormat::RGBA32_FLOAT:
        return GL_FLOAT;

    case ImageFormat::R8_UINT:
    case ImageFormat::RGB8_UINT:
    case ImageFormat::RGBA8_UINT:
        return GL_UNSIGNED_BYTE;
    case ImageFormat::R16_UINT:
    case ImageFormat::RGB16_UINT:
    case ImageFormat::RGBA16_UINT:
        return GL_UNSIGNED_SHORT;
    case ImageFormat::R32_UINT:
    case ImageFormat::RGB32_UINT:
    case ImageFormat::RGBA32_UINT:
        return GL_UNSIGNED_INT;

    case ImageFormat::R8_INT:
    case ImageFormat::RGB8_INT:
    case ImageFormat::RGBA8_INT:
        return GL_BYTE;
    case ImageFormat::R16_INT:
    case ImageFormat::RGB16_INT:
    case ImageFormat::RGBA16_INT:
        return GL_SHORT;
    case ImageFormat::R32_INT:
    case ImageFormat::RGB32_INT:
    case ImageFormat::RGBA32_INT:
        return GL_INT;

    case ImageFormat::RGB8_SRGB:
    case ImageFormat::RGBA8_SRGB:
    case ImageFormat::BGR8_SRGB:
    case ImageFormat::BGRA8_SRGB:
        return GL_UNSIGNED_BYTE;

    case ImageFormat::D16_UNORM:
        return GL_UNSIGNED_SHORT;
    case ImageFormat::D32_FLOAT:
        return GL_FLOAT;
    case ImageFormat::D24_UNORM_S8_UINT:
        return GL_UNSIGNED_INT_24_8;
    case ImageFormat::D32_FLOAT_S8_UINT:
        return GL_FLOAT_32_UNSIGNED_INT_24_8_REV;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

constexpr int convertGL(const ImageType& type)
{
    switch (type) {
    case ImageType::TYPE_1D:
        return GL_TEXTURE_1D;
    case ImageType::TYPE_2D:
        return GL_TEXTURE_2D;
    case ImageType::TYPE_3D:
        return GL_TEXTURE_3D;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

constexpr int convertGL(const ImageUsage& usage)
{
    switch (usage) {
    case ImageUsage::TEXTURE:
        return GL_TEXTURE_2D;
    case ImageUsage::TEXTURE_CUBEMAP:
        return GL_TEXTURE_CUBE_MAP;
    case ImageUsage::RENDER_TARGET:
        return GL_FRAMEBUFFER;
    case ImageUsage::DEPTH_BUFFER:
        return GL_DEPTH_ATTACHMENT;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

constexpr int convertGL(const SamplerFilteringMode& mode)
{
    switch (mode) {
    case SamplerFilteringMode::LINEAR:
        return GL_LINEAR;
    case SamplerFilteringMode::NEAREST:
        return GL_NEAREST;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

constexpr int convertGL(const SamplerAddressMode& mode)
{
    switch (mode) {
    case SamplerAddressMode::CLAMP:
        return GL_CLAMP_TO_EDGE;
    case SamplerAddressMode::CLAMP_BORDER:
        return GL_CLAMP_TO_BORDER;
    case SamplerAddressMode::REPEAT:
        return GL_REPEAT;
    case SamplerAddressMode::MIRRORED_REPEAT:
        return GL_MIRRORED_REPEAT;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

constexpr int convertMipmapModeGL(const SamplerFilteringMode& mode)
{
    switch (mode) {
    case SamplerFilteringMode::LINEAR:
        return GL_LINEAR_MIPMAP_LINEAR;
    case SamplerFilteringMode::NEAREST:
        return GL_NEAREST_MIPMAP_NEAREST;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

class GLImage : public Image {
public:
    GLImage();
    GLImage(const ImageSpecification& spec, AssetHandle id);
    ~GLImage();

    void Destroy() override;

    int GetGLTextureID() { return m_TextureID; }

    const ImageSpecification& GetSpecification() const override { return m_Specification; }

private:
    void CreateTexture();
    void CreateRenderTarget();
    void CreateDepthBuffer();

private:
    ImageSpecification m_Specification;

    uint32_t m_TextureID;
};

class GLImageSampler : public ImageSampler {
public:
    GLImageSampler(const ImageSamplerSpecification& spec);
    ~GLImageSampler();

    void Destroy() override;

    const ImageSamplerSpecification& GetSpecification() const override { return m_Specification; }

private:
    ImageSamplerSpecification m_Specification;
};

}
