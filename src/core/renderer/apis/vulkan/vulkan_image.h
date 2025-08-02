#pragma once

#include "vulkan_common.h"
#include "vulkan_device_cmd_buffer.h"
#include "vulkan_pipeline_stage.h"

#include "core/renderer/image.h"
#include <vk_mem_alloc.h>

namespace Tabby {

constexpr VkFormat convertVk(const ImageFormat& format)
{
    switch (format) {
    case ImageFormat::R8_UNORM:
        return VK_FORMAT_R8_UNORM;
    case ImageFormat::RGB8_UNORM:
        return VK_FORMAT_R8G8B8_UNORM;
    case ImageFormat::RGBA8_UNORM:
        return VK_FORMAT_R8G8B8A8_UNORM;
    case ImageFormat::BGR8_UNORM:
        return VK_FORMAT_B8G8R8_UNORM;
    case ImageFormat::BGRA8_UNORM:
        return VK_FORMAT_B8G8R8A8_UNORM;
    case ImageFormat::R16_UNORM:
        return VK_FORMAT_R16_UNORM;
    case ImageFormat::RGB16_UNORM:
        return VK_FORMAT_R16G16B16_UNORM;
    case ImageFormat::RGBA16_UNORM:
        return VK_FORMAT_R16G16B16A16_UNORM;

    case ImageFormat::R8_SNORM:
        return VK_FORMAT_R8_SNORM;
    case ImageFormat::RGB8_SNORM:
        return VK_FORMAT_R8G8B8_SNORM;
    case ImageFormat::RGBA8_SNORM:
        return VK_FORMAT_R8G8B8A8_SNORM;
    case ImageFormat::R16_SNORM:
        return VK_FORMAT_R16_SNORM;
    case ImageFormat::RGB16_SNORM:
        return VK_FORMAT_R16G16B16_SNORM;
    case ImageFormat::RGBA16_SNORM:
        return VK_FORMAT_R16G16B16A16_SNORM;

    case ImageFormat::R16_FLOAT:
        return VK_FORMAT_R16_SFLOAT;
    case ImageFormat::RGB16_FLOAT:
        return VK_FORMAT_R16G16B16_SFLOAT;
    case ImageFormat::RGBA16_FLOAT:
        return VK_FORMAT_R16G16B16A16_SFLOAT;
    case ImageFormat::R32_FLOAT:
        return VK_FORMAT_R32_SFLOAT;
    case ImageFormat::RGB32_FLOAT:
        return VK_FORMAT_R32G32B32_SFLOAT;
    case ImageFormat::RGBA32_FLOAT:
        return VK_FORMAT_R32G32B32A32_SFLOAT;

    case ImageFormat::R8_UINT:
        return VK_FORMAT_R8_UINT;
    case ImageFormat::RGB8_UINT:
        return VK_FORMAT_R8G8B8_UINT;
    case ImageFormat::RGBA8_UINT:
        return VK_FORMAT_R8G8B8A8_UINT;
    case ImageFormat::R16_UINT:
        return VK_FORMAT_R16_UINT;
    case ImageFormat::RGB16_UINT:
        return VK_FORMAT_R16G16B16_UINT;
    case ImageFormat::RGBA16_UINT:
        return VK_FORMAT_R16G16B16A16_UINT;
    case ImageFormat::R32_UINT:
        return VK_FORMAT_R32_UINT;
    case ImageFormat::RGB32_UINT:
        return VK_FORMAT_R32G32B32_UINT;
    case ImageFormat::RGBA32_UINT:
        return VK_FORMAT_R32G32B32A32_UINT;

    case ImageFormat::R8_INT:
        return VK_FORMAT_R8_SINT;
    case ImageFormat::RGB8_INT:
        return VK_FORMAT_R8G8B8_SINT;
    case ImageFormat::RGBA8_INT:
        return VK_FORMAT_R8G8B8A8_SINT;
    case ImageFormat::R16_INT:
        return VK_FORMAT_R16_SINT;
    case ImageFormat::RGB16_INT:
        return VK_FORMAT_R16G16B16_SINT;
    case ImageFormat::RGBA16_INT:
        return VK_FORMAT_R16G16B16A16_SINT;
    case ImageFormat::R32_INT:
        return VK_FORMAT_R32_SINT;
    case ImageFormat::RGB32_INT:
        return VK_FORMAT_R32G32B32_SINT;
    case ImageFormat::RGBA32_INT:
        return VK_FORMAT_R32G32B32A32_SINT;

    case ImageFormat::RGB8_SRGB:
        return VK_FORMAT_R8G8B8_SRGB;
    case ImageFormat::RGBA8_SRGB:
        return VK_FORMAT_R8G8B8A8_SRGB;
    case ImageFormat::BGR8_SRGB:
        return VK_FORMAT_B8G8R8_SRGB;
    case ImageFormat::BGRA8_SRGB:
        return VK_FORMAT_B8G8R8A8_SRGB;

    case ImageFormat::D16_UNORM:
        return VK_FORMAT_D16_UNORM;
    case ImageFormat::D32_FLOAT:
        return VK_FORMAT_D32_SFLOAT;
    case ImageFormat::D24_UNORM_S8_UINT:
        return VK_FORMAT_D24_UNORM_S8_UINT;
    case ImageFormat::D32_FLOAT_S8_UINT:
        return VK_FORMAT_D32_SFLOAT_S8_UINT;
    default:
        TB_CORE_ASSERT(false);
        return VK_FORMAT_R8G8B8_UNORM;
    }
}

constexpr ImageFormat convertVk(const VkFormat& format)
{
    switch (format) {
    case VK_FORMAT_R8_UNORM:
        return ImageFormat::R8_UNORM;
    case VK_FORMAT_R8G8B8_UNORM:
        return ImageFormat::RGB8_UNORM;
    case VK_FORMAT_R8G8B8A8_UNORM:
        return ImageFormat::RGBA8_UNORM;
    case VK_FORMAT_B8G8R8_UNORM:
        return ImageFormat::BGR8_UNORM;
    case VK_FORMAT_B8G8R8A8_UNORM:
        return ImageFormat::BGRA8_UNORM;
    case VK_FORMAT_R16_UNORM:
        return ImageFormat::R16_UNORM;
    case VK_FORMAT_R16G16B16_UNORM:
        return ImageFormat::RGB16_UNORM;
    case VK_FORMAT_R16G16B16A16_UNORM:
        return ImageFormat::RGBA16_UNORM;

    case VK_FORMAT_R8_SNORM:
        return ImageFormat::R8_SNORM;
    case VK_FORMAT_R8G8B8_SNORM:
        return ImageFormat::RGB8_SNORM;
    case VK_FORMAT_R8G8B8A8_SNORM:
        return ImageFormat::RGBA8_SNORM;
    case VK_FORMAT_R16_SNORM:
        return ImageFormat::R16_SNORM;
    case VK_FORMAT_R16G16B16_SNORM:
        return ImageFormat::RGB16_SNORM;
    case VK_FORMAT_R16G16B16A16_SNORM:
        return ImageFormat::RGBA16_SNORM;

    case VK_FORMAT_R16_SFLOAT:
        return ImageFormat::R16_FLOAT;
    case VK_FORMAT_R16G16B16_SFLOAT:
        return ImageFormat::RGB16_FLOAT;
    case VK_FORMAT_R16G16B16A16_SFLOAT:
        return ImageFormat::RGBA16_FLOAT;
    case VK_FORMAT_R32_SFLOAT:
        return ImageFormat::R32_FLOAT;
    case VK_FORMAT_R32G32B32_SFLOAT:
        return ImageFormat::RGB32_FLOAT;
    case VK_FORMAT_R32G32B32A32_SFLOAT:
        return ImageFormat::RGBA32_FLOAT;

    case VK_FORMAT_R8_UINT:
        return ImageFormat::R8_UINT;
    case VK_FORMAT_R8G8B8_UINT:
        return ImageFormat::RGB8_UINT;
    case VK_FORMAT_R8G8B8A8_UINT:
        return ImageFormat::RGBA8_UINT;
    case VK_FORMAT_R16_UINT:
        return ImageFormat::R16_UINT;
    case VK_FORMAT_R16G16B16_UINT:
        return ImageFormat::RGB16_UINT;
    case VK_FORMAT_R16G16B16A16_UINT:
        return ImageFormat::RGBA16_UINT;
    case VK_FORMAT_R32_UINT:
        return ImageFormat::R32_UINT;
    case VK_FORMAT_R32G32B32_UINT:
        return ImageFormat::RGB32_UINT;
    case VK_FORMAT_R32G32B32A32_UINT:
        return ImageFormat::RGBA32_UINT;

    case VK_FORMAT_R8_SINT:
        return ImageFormat::R8_INT;
    case VK_FORMAT_R8G8B8_SINT:
        return ImageFormat::RGB8_INT;
    case VK_FORMAT_R8G8B8A8_SINT:
        return ImageFormat::RGBA8_INT;
    case VK_FORMAT_R16_SINT:
        return ImageFormat::R16_INT;
    case VK_FORMAT_R16G16B16_SINT:
        return ImageFormat::RGB16_INT;
    case VK_FORMAT_R16G16B16A16_SINT:
        return ImageFormat::RGBA16_INT;
    case VK_FORMAT_R32_SINT:
        return ImageFormat::R32_INT;
    case VK_FORMAT_R32G32B32_SINT:
        return ImageFormat::RGB32_INT;
    case VK_FORMAT_R32G32B32A32_SINT:
        return ImageFormat::RGBA32_INT;

    case VK_FORMAT_R8G8B8_SRGB:
        return ImageFormat::RGB8_SRGB;
    case VK_FORMAT_R8G8B8A8_SRGB:
        return ImageFormat::RGBA8_SRGB;
    case VK_FORMAT_B8G8R8_SRGB:
        return ImageFormat::BGR8_SRGB;
    case VK_FORMAT_B8G8R8A8_SRGB:
        return ImageFormat::BGRA8_SRGB;

    case VK_FORMAT_D16_UNORM:
        return ImageFormat::D16_UNORM;
    case VK_FORMAT_D32_SFLOAT:
        return ImageFormat::D32_FLOAT;
    case VK_FORMAT_D24_UNORM_S8_UINT:
        return ImageFormat::D24_UNORM_S8_UINT;
    case VK_FORMAT_D32_SFLOAT_S8_UINT:
        return ImageFormat::D32_FLOAT_S8_UINT;

    default:
        TB_CORE_ASSERT(false);
        return ImageFormat::RGB8_UNORM;
    }
}

constexpr VkImageType convertVk(const ImageType& type)
{
    switch (type) {
    case ImageType::TYPE_1D:
        return VK_IMAGE_TYPE_1D;
    case ImageType::TYPE_2D:
        return VK_IMAGE_TYPE_2D;
    case ImageType::TYPE_3D:
        return VK_IMAGE_TYPE_3D;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

constexpr VkImageUsageFlagBits convertVk(const ImageUsage& usage)
{
    switch (usage) {
    case ImageUsage::TEXTURE:
    case ImageUsage::TEXTURE_CUBEMAP:
        return VK_IMAGE_USAGE_SAMPLED_BIT;
    case ImageUsage::RENDER_TARGET:
        return VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    case ImageUsage::DEPTH_BUFFER:
        return VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

constexpr VkFilter convertVk(const SamplerFilteringMode& mode)
{
    switch (mode) {
    case SamplerFilteringMode::LINEAR:
        return VK_FILTER_LINEAR;
    case SamplerFilteringMode::NEAREST:
        return VK_FILTER_NEAREST;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

constexpr VkSamplerAddressMode convertVk(const SamplerAddressMode& mode)
{
    switch (mode) {
    case SamplerAddressMode::CLAMP:
        return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    case SamplerAddressMode::CLAMP_BORDER:
        return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    case SamplerAddressMode::REPEAT:
        return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    case SamplerAddressMode::MIRRORED_REPEAT:
        return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

constexpr VkSamplerMipmapMode convertMipmapModeVk(const SamplerFilteringMode& mode)
{
    switch (mode) {
    case SamplerFilteringMode::LINEAR:
        return VK_SAMPLER_MIPMAP_MODE_LINEAR;
    case SamplerFilteringMode::NEAREST:
        return VK_SAMPLER_MIPMAP_MODE_NEAREST;
    default:
        TB_CORE_ASSERT(false);
        break;
    }
}

class VulkanImage : public Image {
public:
    VulkanImage();
    VulkanImage(const ImageSpecification& spec, VkImage image, VkImageView view);
    VulkanImage(const ImageSpecification& spec, AssetHandle id);
    VulkanImage(const ImageSpecification& spec, const std::vector<RGBA8> data, const AssetHandle& id);
    VulkanImage(std::filesystem::path path);
    ~VulkanImage();

    void CreateFromRaw(const ImageSpecification& spec, VkImage image, VkImageView view);
    void Destroy() override;

    VkImage GetVkImage() const { return m_Image; }
    VkImageView GetVkImageView() const { return m_ImageView; }
    bool IsCreatedFromRaw() const { return m_CreatedFromRaw; }
    const ImageSpecification& GetSpecification() const override { return m_Specification; }

    VkImageLayout GetCurrentLayout() const { return m_CurrentLayout; }
    // It is supposed that image has actually already been transitioned into layout.
    void SetCurrentLayout(VkImageLayout layout) { m_CurrentLayout = layout; }
    void SetLayout(
        VulkanDeviceCmdBuffer* cmd_buffer,
        VkImageLayout new_layout,
        uint32_t baseMipLevel = 0,
        uint32_t levelCount = VK_REMAINING_MIP_LEVELS,
        uint32_t baseArrayLayer = 0,
        uint32_t layerCount = VK_REMAINING_ARRAY_LAYERS);

private:
    void CreateTexture();
    void CreateRenderTarget();
    void CreateDepthBuffer();

private:
    ImageSpecification m_Specification;

    VkImage m_Image;
    VmaAllocation m_Allocation;
    VkImageView m_ImageView;
    VkImageLayout m_CurrentLayout;
    VkImageAspectFlags m_AspectMask;

    bool m_CreatedFromRaw;
};

class VulkanImageSampler : public ImageSampler {
public:
    VulkanImageSampler(const ImageSamplerSpecification& spec);
    ~VulkanImageSampler();

    void Destroy() override;

    VkSampler GetVkSampler() const { return m_Sampler; }
    const ImageSamplerSpecification& GetSpecification() const override { return m_Specification; }

private:
    VkSampler m_Sampler;
    ImageSamplerSpecification m_Specification;
};

}
