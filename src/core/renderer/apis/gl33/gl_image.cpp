#include "gl_image.h"

#include "core/foundation/util.h"

namespace Tabby {

GLImage::GLImage()
    : Image(0)
    , m_Specification()
{
}

GLImage::GLImage(const ImageSpecification& spec, AssetHandle id)
    : GLImage()
{
    Handle = id;
    m_Specification = spec;

    TB_CORE_ASSERT_TAGGED(!(m_Specification.type == ImageType::TYPE_3D && m_Specification.array_layers > 1), "3D image arrays are not supported.");
    TB_CORE_ASSERT_TAGGED(m_Specification.usage != ImageUsage::TEXTURE_CUBEMAP || (m_Specification.usage == ImageUsage::TEXTURE_CUBEMAP && m_Specification.type == ImageType::TYPE_2D), "Cubemap needs to be 2D image.");
    TB_CORE_ASSERT_TAGGED((m_Specification.generate_mips && m_Specification.mip_levels == 1) || !m_Specification.generate_mips, "Mip level must be 1 when mip map need to be generated.");

    switch (spec.usage) {
    case ImageUsage::TEXTURE:
    case ImageUsage::TEXTURE_CUBEMAP:
        CreateTexture();
        break;
    case ImageUsage::RENDER_TARGET:
        CreateRenderTarget();
        break;
    case ImageUsage::DEPTH_BUFFER:
        CreateDepthBuffer();
        break;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

GLImage::~GLImage()
{
}

void GLImage::Destroy()
{
    glDeleteTextures(1, &m_TextureID);
}

void GLImage::CreateTexture()
{
    GLenum target;
    bool is_cubemap = m_Specification.usage == ImageUsage::TEXTURE_CUBEMAP;

    switch (m_Specification.type) {
    case ImageType::TYPE_1D:
        target = GL_TEXTURE_1D;
        break;
    case ImageType::TYPE_2D:
        target = is_cubemap ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
        break;
    case ImageType::TYPE_3D:
        target = GL_TEXTURE_3D;
        break;
    default:
        TB_CORE_ASSERT(false);
        return;
    }

    glGenTextures(1, &m_TextureID);
    glBindTexture(target, m_TextureID);

    GLenum internal_format = convertGLInternalFormat(m_Specification.format);
    GLenum format = convertGLFormat(m_Specification.format);
    GLenum type = convertGLFormatType(m_Specification.format);

    if (is_cubemap) {
        for (int face = 0; face < 6; ++face) {
            glTexImage2D(
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + face,
                0,
                internal_format,
                m_Specification.extent.x,
                m_Specification.extent.y,
                0,
                format,
                type,
                nullptr);
        }
    } else {
        if (target == GL_TEXTURE_1D) {
            glTexImage1D(target, 0, internal_format, m_Specification.extent.x, 0, format, type, nullptr);
        } else if (target == GL_TEXTURE_2D) {
            glTexImage2D(target, 0, internal_format, m_Specification.extent.x, m_Specification.extent.y, 0, format, type, nullptr);
        } else if (target == GL_TEXTURE_3D) {
            glTexImage3D(target, 0, internal_format, m_Specification.extent.x, m_Specification.extent.y, m_Specification.extent.z, 0, format, type, nullptr);
        }
    }

    if (m_Specification.generate_mips)
        glGenerateMipmap(target);

    glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (target == GL_TEXTURE_3D)
        glTexParameteri(target, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(target, 0);
}

void GLImage::CreateRenderTarget()
{
    glGenTextures(1, &m_TextureID);
    glBindTexture(GL_TEXTURE_2D, m_TextureID);

    GLenum internal_format = convertGLInternalFormat(m_Specification.format);
    GLenum format = convertGLFormat(m_Specification.format);
    GLenum type = convertGLFormatType(m_Specification.format);

    glTexImage2D(
        GL_TEXTURE_2D, 0,
        internal_format,
        m_Specification.extent.x,
        m_Specification.extent.y,
        0,
        format,
        type,
        nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void GLImage::CreateDepthBuffer()
{
    glGenTextures(1, &m_TextureID);
    glBindTexture(GL_TEXTURE_2D, m_TextureID);

    GLenum internal_format = convertGLInternalFormat(m_Specification.format);
    GLenum format = convertGLFormat(m_Specification.format);
    GLenum type = convertGLFormatType(m_Specification.format);

    glTexImage2D(
        GL_TEXTURE_2D, 0,
        internal_format,
        m_Specification.extent.x,
        m_Specification.extent.y,
        0,
        format,
        type,
        nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

/*
 *	SAMPLER METHODS' DEFINITIONS
 */

GLImageSampler::GLImageSampler(const ImageSamplerSpecification& spec)
    : m_Specification(spec)
{
    // GLenum min_filter_gl = (mipmap_filter == SamplerFilteringMode::LINEAR)
    //     ? (min_filter == SamplerFilteringMode::LINEAR ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR)
    //     : (min_filter == SamplerFilteringMode::LINEAR ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST);
    //
    // GLenum mag_filter_gl = convert_gl_filtering_mode(mag_filter);
    // GLenum wrap_mode = convert_gl_address_mode(address_mode);
    //
    // glTexParameteri(target, GL_TEXTURE_MIN_FILTER, min_filter_gl);
    // glTexParameteri(target, GL_TEXTURE_MAG_FILTER, mag_filter_gl);
    // glTexParameteri(target, GL_TEXTURE_WRAP_S, wrap_mode);
    // glTexParameteri(target, GL_TEXTURE_WRAP_T, wrap_mode);
    // if (target == GL_TEXTURE_3D || target == GL_TEXTURE_CUBE_MAP)
    //     glTexParameteri(target, GL_TEXTURE_WRAP_R, wrap_mode);
    //
    // glTexParameterf(target, GL_TEXTURE_MIN_LOD, min_lod);
    // glTexParameterf(target, GL_TEXTURE_MAX_LOD, max_lod);
    // glTexParameterf(target, GL_TEXTURE_LOD_BIAS, lod_bias);
    //
    // requires extention
    // if (anisotropy_level > 1) {
    //     float level = (float)anisotropy_level;
    //     GLfloat max_aniso;
    //     glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &max_aniso);
    //     level = glm::min(level, max_aniso);
    //     glTexParameterf(target, GL_TEXTURE_MAX_ANISOTROPY_EXT, level);
    // }
}

GLImageSampler::~GLImageSampler()
{
}

void GLImageSampler::Destroy()
{
}

}
