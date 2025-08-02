#include "vulkan_image.h"
#include "vulkan_device_cmd_buffer.h"
#include "vulkan_graphics_context.h"
#include "vulkan_memory_allocator.h"
#include "vulkan_device_buffer.h"
#include "vulkan_device.h"
#include "vulkan_image.h"

#include "core/foundation/util.h"

namespace Tabby {

VulkanImage::VulkanImage()
    : Image(0)
    , m_Specification()
    , m_Image(VK_NULL_HANDLE)
    , m_Allocation(VK_NULL_HANDLE)
    , m_ImageView(VK_NULL_HANDLE)
    , m_CurrentLayout(VK_IMAGE_LAYOUT_UNDEFINED)
    , m_CreatedFromRaw(false)
{
}

VulkanImage::VulkanImage(const ImageSpecification& spec, AssetHandle id)
    : VulkanImage()
{

    Handle = id;
    m_Specification = spec;

    TB_CORE_ASSERT_TAGGED(!(m_Specification.type == ImageType::TYPE_3D && m_Specification.array_layers > 1), "3D image arrays are not supported.");
    TB_CORE_ASSERT_TAGGED(m_Specification.usage != ImageUsage::TEXTURE_CUBEMAP || (m_Specification.usage == ImageUsage::TEXTURE_CUBEMAP && m_Specification.type == ImageType::TYPE_2D), "Cubemap needs to be 2D image.");
    TB_CORE_ASSERT_TAGGED((m_Specification.generate_mips && m_Specification.mip_levels == 1) || !m_Specification.generate_mips, "Mip level must be 1 when mip map need to be generated.");

    switch (m_Specification.usage) {
    case ImageUsage::TEXTURE:
    case ImageUsage::TEXTURE_CUBEMAP:
        this->CreateTexture();
        break;
    case ImageUsage::RENDER_TARGET:
        this->CreateRenderTarget();
        break;
    case ImageUsage::DEPTH_BUFFER:
        this->CreateDepthBuffer();
        break;
    default:
        TB_CORE_ASSERT(false);
        break;
    }

    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_IMAGE, (uint64_t)m_Image, spec.name);
    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_IMAGE_VIEW, (uint64_t)m_ImageView, fmt::format("{}_view", spec.name));
}

VulkanImage::VulkanImage(const ImageSpecification& spec, VkImage image, VkImageView view)
    : VulkanImage()
{
    m_CreatedFromRaw = true;
    m_AspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    this->CreateFromRaw(spec, image, view);

    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_IMAGE, (uint64_t)m_Image, spec.name);
    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_IMAGE_VIEW, (uint64_t)m_ImageView, fmt::format("{}_view", spec.name));
}

VulkanImage::~VulkanImage()
{
}

void VulkanImage::Destroy()
{
    if (m_CreatedFromRaw)
        return;

    auto device = VulkanGraphicsContext::Get()->GetDevice();
    auto allocator = VulkanMemoryAllocator::Get();

    vkDestroyImageView(device->GetVkDevice(), m_ImageView, nullptr);
    allocator->DestroyImage(&m_Image, &m_Allocation);

    m_ImageView = VK_NULL_HANDLE;
}

// From bgfx, thx
void VulkanImage::SetLayout(VulkanDeviceCmdBuffer* cmd_buffer, VkImageLayout new_layout,
    uint32_t base_mip_level,
    uint32_t level_count,
    uint32_t base_array_layer,
    uint32_t layer_count)
{

    if (m_CurrentLayout == new_layout) {
        return;
    }

    TB_CORE_ASSERT_TAGGED(
        new_layout != VK_IMAGE_LAYOUT_UNDEFINED && new_layout != VK_IMAGE_LAYOUT_PREINITIALIZED,
        "new_layout cannot use VK_IMAGE_LAYOUT_UNDEFINED or VK_IMAGE_LAYOUT_PREINITIALIZED.");

    constexpr VkPipelineStageFlags depth_stage_mask = 0
        | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT
        | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;

    constexpr VkPipelineStageFlags sampled_stage_mask = 0
        | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT
        | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
        | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;

    VkPipelineStageFlags src_stage_mask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    VkPipelineStageFlags dst_stage_mask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;

    VkAccessFlags src_access_mask = 0;
    VkAccessFlags dst_access_mask = 0;

    const VkImageLayout old_layout = m_CurrentLayout;

    switch (old_layout) {
    case VK_IMAGE_LAYOUT_UNDEFINED:
        break;

    case VK_IMAGE_LAYOUT_GENERAL:
        src_stage_mask = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
        src_access_mask = VK_ACCESS_MEMORY_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
        src_stage_mask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        src_access_mask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        src_stage_mask = depth_stage_mask;
        src_access_mask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
        src_stage_mask = depth_stage_mask | sampled_stage_mask;
        break;

    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
        src_stage_mask = sampled_stage_mask;
        break;

    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
        src_stage_mask = VK_PIPELINE_STAGE_TRANSFER_BIT;
        break;

    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
        src_stage_mask = VK_PIPELINE_STAGE_TRANSFER_BIT;
        src_access_mask = VK_ACCESS_TRANSFER_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_PREINITIALIZED:
        src_stage_mask = VK_PIPELINE_STAGE_HOST_BIT;
        src_access_mask = VK_ACCESS_HOST_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
        break;

    default:
        TB_CORE_ASSERT_TAGGED(false, "Unknown image layout.");
        break;
    }

    switch (new_layout) {
    case VK_IMAGE_LAYOUT_GENERAL:
        dst_stage_mask = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
        dst_access_mask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
        dst_stage_mask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dst_access_mask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        dst_stage_mask = depth_stage_mask;
        dst_access_mask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
        dst_stage_mask = depth_stage_mask | sampled_stage_mask;
        dst_access_mask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
        break;

    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
        dst_stage_mask = sampled_stage_mask;
        dst_access_mask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
        break;

    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
        dst_stage_mask = VK_PIPELINE_STAGE_TRANSFER_BIT;
        dst_access_mask = VK_ACCESS_TRANSFER_READ_BIT;
        break;

    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
        dst_stage_mask = VK_PIPELINE_STAGE_TRANSFER_BIT;
        dst_access_mask = VK_ACCESS_TRANSFER_WRITE_BIT;
        break;

    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
        // vkQueuePresentKHR performs automatic visibility operations
        break;

    default:
        TB_CORE_ASSERT_TAGGED(false, "Unknown image layout.");
        break;
    }

    VkImageMemoryBarrier imb {};
    imb.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    imb.pNext = NULL;
    imb.srcAccessMask = src_access_mask;
    imb.dstAccessMask = dst_access_mask;
    imb.oldLayout = old_layout;
    imb.newLayout = new_layout;
    imb.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imb.image = m_Image;
    imb.subresourceRange.aspectMask = m_AspectMask;
    imb.subresourceRange.baseMipLevel = base_mip_level;
    imb.subresourceRange.levelCount = level_count;
    imb.subresourceRange.baseArrayLayer = base_array_layer;
    imb.subresourceRange.layerCount = layer_count;
    vkCmdPipelineBarrier(cmd_buffer->GetVkCommandBuffer(), src_stage_mask, dst_stage_mask, 0, 0, NULL, 0, NULL, 1, &imb);

    m_CurrentLayout = new_layout;
}

void VulkanImage::CreateTexture()
{
    m_AspectMask = VK_IMAGE_ASPECT_COLOR_BIT;

    auto device = VulkanGraphicsContext::Get()->GetDevice();

    VkImageFormatProperties image_format_properties = {};
    VkFilter blit_filter = VK_FILTER_LINEAR;
    VkImageCreateInfo texture_create_info = {};
    VkImageType image_type;
    VkImageViewType view_type;

    switch (m_Specification.type) {
    case ImageType::TYPE_1D:
        image_type = VK_IMAGE_TYPE_1D;
        view_type = m_Specification.array_layers > 1 ? VK_IMAGE_VIEW_TYPE_1D_ARRAY : VK_IMAGE_VIEW_TYPE_1D;
        break;
    case ImageType::TYPE_2D:
        image_type = VK_IMAGE_TYPE_2D;
        if (m_Specification.usage == ImageUsage::TEXTURE_CUBEMAP)
            view_type = m_Specification.array_layers > 1 ? VK_IMAGE_VIEW_TYPE_CUBE_ARRAY : VK_IMAGE_VIEW_TYPE_CUBE;
        else
            view_type = m_Specification.array_layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
        break;
    case ImageType::TYPE_3D:
        image_type = VK_IMAGE_TYPE_3D;
        TB_CORE_ASSERT_TAGGED(!(m_Specification.array_layers > 1), "3D image arrays are not supported");
        view_type = VK_IMAGE_VIEW_TYPE_3D;
        break;

    default:
        TB_CORE_ASSERT(false);
        break;
    }

    // Image creation
    {
        texture_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        texture_create_info.format = convertVk(m_Specification.format);
        texture_create_info.tiling = VK_IMAGE_TILING_OPTIMAL;
        texture_create_info.imageType = image_type;
        texture_create_info.samples = VK_SAMPLE_COUNT_1_BIT;
        texture_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        texture_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        texture_create_info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        texture_create_info.arrayLayers = m_Specification.array_layers;
        texture_create_info.mipLevels = m_Specification.mip_levels;
        texture_create_info.extent = { m_Specification.extent.x, m_Specification.extent.y, m_Specification.extent.z };

        if (m_Specification.usage == ImageUsage::TEXTURE_CUBEMAP) {

            texture_create_info.arrayLayers *= 6;
            texture_create_info.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
            m_Specification.array_layers = texture_create_info.arrayLayers;
        }

        if (m_Specification.generate_mips)
            texture_create_info.usage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;

        VK_CHECK_RESULT(vkGetPhysicalDeviceImageFormatProperties(device->GetPhysicalDevice()->GetVkPhysicalDevice(),
            convertVk(m_Specification.format),
            convertVk(m_Specification.type),
            texture_create_info.tiling,
            texture_create_info.usage,
            texture_create_info.flags,
            &image_format_properties));

        TB_CORE_ASSERT_TAGGED(m_Specification.array_layers <= image_format_properties.maxArrayLayers, "Such amount of array layers are not supported.");
        TB_CORE_ASSERT_TAGGED(m_Specification.extent.x <= image_format_properties.maxExtent.width, "Such width is not supported.");
        TB_CORE_ASSERT_TAGGED(m_Specification.extent.y <= image_format_properties.maxExtent.height, "Such height is not supported.");
        TB_CORE_ASSERT_TAGGED(m_Specification.extent.z <= image_format_properties.maxExtent.depth, "Such width is not supported.");

        if (m_Specification.generate_mips) {

            VkFormatProperties format_properties;
            VkFormatFeatureFlags format_feature_flags;
            VkFormatFeatureFlags needed_features
                = VK_FORMAT_FEATURE_BLIT_DST_BIT | VK_FORMAT_FEATURE_BLIT_SRC_BIT;

            vkGetPhysicalDeviceFormatProperties(device->GetPhysicalDevice()->GetVkPhysicalDevice(),
                texture_create_info.format,
                &format_properties);

            if (texture_create_info.tiling == VK_IMAGE_TILING_OPTIMAL)
                format_feature_flags = format_properties.optimalTilingFeatures;
            else
                format_feature_flags = format_properties.linearTilingFeatures;

            TB_CORE_ASSERT((format_feature_flags & needed_features) == needed_features);

            if (format_feature_flags & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)
                blit_filter = VK_FILTER_LINEAR;
            else
                blit_filter = VK_FILTER_NEAREST;

            texture_create_info.mipLevels = Utils::ComputeMipLevels(m_Specification.extent.x, m_Specification.extent.y, m_Specification.extent.z);
        } else {
            texture_create_info.mipLevels = m_Specification.mip_levels;
        }

        TB_CORE_ASSERT_TAGGED(m_Specification.mip_levels <= image_format_properties.maxMipLevels, "Such amount of mip map levels are not supported.");

        auto allocator = VulkanMemoryAllocator::Get();
        m_Allocation = allocator->AllocateImage(&texture_create_info, 0, &m_Image);
    }

    // Copy
    {

        std::vector<VkBufferImageCopy> copy_regions(texture_create_info.mipLevels);

        DeviceBufferSpecification staging_buffer_spec = {};
        staging_buffer_spec.size = m_Specification.pixels.size();
        staging_buffer_spec.memory_usage = DeviceBufferMemoryUsage::COHERENT_WRITE;
        staging_buffer_spec.buffer_usage = DeviceBufferUsage::STAGING_BUFFER;
        staging_buffer_spec.name = "texture_staging_buffer";

        VulkanDeviceBuffer staging_buffer(staging_buffer_spec, m_Specification.pixels.data(), m_Specification.pixels.size());

        VulkanDeviceCmdBuffer copy_buffer = device->AllocateTransientCmdBuffer();

        SetLayout(&copy_buffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

        uint32_t layer_count = texture_create_info.arrayLayers == 0 ? 1 : texture_create_info.arrayLayers;
        uint32_t mip_copy_count = m_Specification.mip_levels == 0 ? 1 : m_Specification.mip_levels;
        std::vector<VkBufferImageCopy> buffer_copy_regions(mip_copy_count);

        uint32_t offset = 0;
        for (int i = 0; i < mip_copy_count; i++) {
            buffer_copy_regions[i].imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            buffer_copy_regions[i].imageSubresource.mipLevel = i;
            buffer_copy_regions[i].imageSubresource.baseArrayLayer = 0;
            buffer_copy_regions[i].imageSubresource.layerCount = layer_count;
            buffer_copy_regions[i].imageExtent.width = std::max(uint32_t(1), m_Specification.extent.x >> i);
            buffer_copy_regions[i].imageExtent.height = std::max(uint32_t(1), m_Specification.extent.y >> i);
            buffer_copy_regions[i].imageExtent.depth = std::max(uint32_t(1), m_Specification.extent.z >> i);
            buffer_copy_regions[i].bufferOffset = offset;
            offset += (m_Specification.extent.x >> i) * (m_Specification.extent.y >> i) * GetFormatSize(m_Specification.format) * layer_count;
        }

        vkCmdCopyBufferToImage(copy_buffer, staging_buffer.GetVkBuffer(), m_Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, buffer_copy_regions.size(), buffer_copy_regions.data());

        device->ExecuteTransientCmdBuffer(copy_buffer);

        // Generte mips
        if (m_Specification.generate_mips) {

            VulkanDeviceCmdBuffer blit_buffer = device->AllocateTransientCmdBuffer();

            SetLayout(&blit_buffer, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

            for (uint32_t i = 1; i < texture_create_info.mipLevels; i++) {
                VkImageBlit image_blit {};

                // Source
                image_blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                image_blit.srcSubresource.layerCount = m_Specification.array_layers;
                image_blit.srcSubresource.mipLevel = i - 1;
                image_blit.srcOffsets[1].x = std::max(uint32_t(1), m_Specification.extent.x >> (i - 1));
                image_blit.srcOffsets[1].y = std::max(uint32_t(1), m_Specification.extent.y >> (i - 1));
                image_blit.srcOffsets[1].z = std::max(uint32_t(1), m_Specification.extent.z >> (i - 1));

                // Destination
                image_blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                image_blit.dstSubresource.layerCount = m_Specification.array_layers;
                image_blit.dstSubresource.mipLevel = i;
                image_blit.dstOffsets[1].x = std::max(uint32_t(1), m_Specification.extent.x >> i);
                image_blit.dstOffsets[1].y = std::max(uint32_t(1), m_Specification.extent.y >> i);
                image_blit.dstOffsets[1].z = std::max(uint32_t(1), m_Specification.extent.z >> i);

                SetLayout(&blit_buffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, i, 1);

                // Blit from previous level
                vkCmdBlitImage(
                    blit_buffer,
                    m_Image,
                    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                    m_Image,
                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    1,
                    &image_blit,
                    blit_filter);

                SetLayout(&blit_buffer, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, i, 1);
            }

            SetLayout(&blit_buffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

            device->ExecuteTransientCmdBuffer(blit_buffer);

        } else {

            VulkanDeviceCmdBuffer transfer_buffer = device->AllocateTransientCmdBuffer();

            SetLayout(&transfer_buffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

            device->ExecuteTransientCmdBuffer(transfer_buffer);
        }

        // m_CurrentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        m_Specification.pixels.clear();

        staging_buffer.Destroy();
    }

    // ImageView creation
    {
        VkImageViewCreateInfo image_view_create_info = {};
        image_view_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        image_view_create_info.viewType = view_type;
        image_view_create_info.image = m_Image;
        image_view_create_info.format = convertVk(m_Specification.format);
        image_view_create_info.subresourceRange.aspectMask = m_AspectMask;
        image_view_create_info.subresourceRange.baseArrayLayer = 0;
        image_view_create_info.subresourceRange.layerCount = texture_create_info.arrayLayers;
        image_view_create_info.subresourceRange.baseMipLevel = 0;
        image_view_create_info.subresourceRange.levelCount = texture_create_info.mipLevels;
        image_view_create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        image_view_create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        image_view_create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        image_view_create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

        VK_CHECK_RESULT(vkCreateImageView(device->GetVkDevice(), &image_view_create_info, nullptr, &m_ImageView));
    }
}

void VulkanImage::CreateRenderTarget()
{
    m_AspectMask = VK_IMAGE_ASPECT_COLOR_BIT;

    auto device = VulkanGraphicsContext::Get()->GetDevice();

    VkImageCreateInfo render_target_create_info = {};
    render_target_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    render_target_create_info.extent = { m_Specification.extent.x, m_Specification.extent.y, 1 };
    render_target_create_info.imageType = VK_IMAGE_TYPE_2D;
    render_target_create_info.initialLayout = m_CurrentLayout;
    render_target_create_info.mipLevels = 1;
    render_target_create_info.arrayLayers = 1;
    render_target_create_info.format = convertVk(m_Specification.format);
    render_target_create_info.samples = VK_SAMPLE_COUNT_1_BIT; // HACK
    render_target_create_info.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    render_target_create_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    render_target_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    auto allocator = VulkanMemoryAllocator::Get();
    m_Allocation = allocator->AllocateImage(&render_target_create_info, 0, &m_Image);

    VkImageViewCreateInfo image_view_create_info = {};
    image_view_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    image_view_create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    image_view_create_info.image = m_Image;
    image_view_create_info.format = convertVk(m_Specification.format);
    image_view_create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    image_view_create_info.subresourceRange.baseArrayLayer = 0;
    image_view_create_info.subresourceRange.layerCount = 1;
    image_view_create_info.subresourceRange.baseMipLevel = 0;
    image_view_create_info.subresourceRange.levelCount = 1;
    image_view_create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    image_view_create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    image_view_create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    image_view_create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

    VK_CHECK_RESULT(vkCreateImageView(device->GetVkDevice(), &image_view_create_info, nullptr, &m_ImageView));

    Shared<VulkanDeviceCmdBuffer> cmd_buffer = CreateShared<VulkanDeviceCmdBuffer>();

    cmd_buffer->Begin();
    SetLayout(cmd_buffer.get(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    cmd_buffer->End();
    cmd_buffer->Execute(true);
    cmd_buffer->Destroy();
}

void VulkanImage::CreateDepthBuffer()
{
    m_AspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;

    auto device = VulkanGraphicsContext::Get()->GetDevice();

    VkImageCreateInfo depth_buffer_create_info = {};
    depth_buffer_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    depth_buffer_create_info.extent = { m_Specification.extent.x, m_Specification.extent.y, 1 };
    depth_buffer_create_info.imageType = VK_IMAGE_TYPE_2D;
    depth_buffer_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth_buffer_create_info.mipLevels = 1;
    depth_buffer_create_info.arrayLayers = 1;
    depth_buffer_create_info.format = convertVk(m_Specification.format);
    depth_buffer_create_info.samples = VK_SAMPLE_COUNT_1_BIT; // HACK
    depth_buffer_create_info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    depth_buffer_create_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    depth_buffer_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    auto allocator = VulkanMemoryAllocator::Get();
    m_Allocation = allocator->AllocateImage(&depth_buffer_create_info, 0, &m_Image);

    VkImageViewCreateInfo image_view_create_info = {};
    image_view_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    image_view_create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    image_view_create_info.image = m_Image;
    image_view_create_info.format = convertVk(m_Specification.format);
    image_view_create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    image_view_create_info.subresourceRange.baseArrayLayer = 0;
    image_view_create_info.subresourceRange.layerCount = 1;
    image_view_create_info.subresourceRange.baseMipLevel = 0;
    image_view_create_info.subresourceRange.levelCount = 1;
    image_view_create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    image_view_create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    image_view_create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    image_view_create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

    VK_CHECK_RESULT(vkCreateImageView(device->GetVkDevice(), &image_view_create_info, nullptr, &m_ImageView));

    Shared<VulkanDeviceCmdBuffer> cmd_buffer = CreateShared<VulkanDeviceCmdBuffer>();

    cmd_buffer->Begin();
    SetLayout(cmd_buffer.get(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    cmd_buffer->End();
    cmd_buffer->Execute(true);
    cmd_buffer->Destroy();
}

void VulkanImage::CreateFromRaw(const ImageSpecification& spec, VkImage image, VkImageView view)
{
    m_Image = image;
    m_ImageView = view;
    m_Specification = spec;
}

/*
 *	SAMPLER METHODS' DEFINITIONS
 */

VulkanImageSampler::VulkanImageSampler(const ImageSamplerSpecification& spec)
    : m_Sampler(VK_NULL_HANDLE)
    , m_Specification(spec)
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    VkSamplerCreateInfo sampler_create_info = {};
    sampler_create_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_create_info.minFilter = convertVk(spec.min_filtering_mode);
    sampler_create_info.magFilter = convertVk(spec.mag_filtering_mode);
    sampler_create_info.mipmapMode = convertMipmapModeVk(spec.mipmap_filtering_mode);
    sampler_create_info.addressModeU = convertVk(spec.address_mode);
    sampler_create_info.addressModeV = convertVk(spec.address_mode);
    sampler_create_info.addressModeW = convertVk(spec.address_mode);
    sampler_create_info.anisotropyEnable = spec.anisotropic_filtering_level == 1.0f ? VK_FALSE : VK_TRUE;
    sampler_create_info.maxAnisotropy = (float)spec.anisotropic_filtering_level;
    sampler_create_info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    sampler_create_info.unnormalizedCoordinates = VK_FALSE;
    sampler_create_info.compareEnable = VK_FALSE;
    sampler_create_info.compareOp = VK_COMPARE_OP_ALWAYS;
    sampler_create_info.mipLodBias = spec.lod_bias;
    sampler_create_info.minLod = spec.min_lod;
    sampler_create_info.maxLod = spec.max_lod;

    VK_CHECK_RESULT(vkCreateSampler(device->GetVkDevice(), &sampler_create_info, nullptr, &m_Sampler));
}

VulkanImageSampler::~VulkanImageSampler()
{
}

void VulkanImageSampler::Destroy()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();
    vkDestroySampler(device->GetVkDevice(), m_Sampler, nullptr);
    m_Sampler = VK_NULL_HANDLE;
}

}
