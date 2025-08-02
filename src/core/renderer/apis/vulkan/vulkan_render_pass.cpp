#include "vulkan_render_pass.h"

#include "vulkan_graphics_context.h"

namespace Tabby {

VulkanRenderPass::VulkanRenderPass(const RenderPassSpecification& spec)
    : m_Specification(spec)
    , m_RenderPass(VK_NULL_HANDLE)
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    bool has_depth = false;
    std::vector<VkAttachmentReference> color_attachment_references;
    std::vector<VkAttachmentDescription> attachments;
    VkAttachmentReference depth_attachment_reference = {};

    for (int i = 0; i < m_Specification.attachments.size(); i++) {
        const auto& attachment = spec.attachments[i];
        TB_CORE_ASSERT_TAGGED(attachment.usage == ImageUsage::RENDER_TARGET || attachment.usage == ImageUsage::DEPTH_BUFFER, "Attchment needs to be render target or depth buffer.");
        TB_CORE_ASSERT_TAGGED(attachment.usage != ImageUsage::DEPTH_BUFFER || !has_depth, "There is depth buffer already attached.");

        if (attachment.usage == ImageUsage::RENDER_TARGET) {
            auto& color_attachment = attachments.emplace_back();
            color_attachment.format = convertVk(attachment.format);
            color_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
            color_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            color_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            color_attachment.initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            color_attachment.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

            color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;

            auto& color_attachment_reference = color_attachment_references.emplace_back();
            color_attachment_reference.attachment = i;
            color_attachment_reference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        } else {

            auto& depth_attachment = attachments.emplace_back();
            depth_attachment.format = convertVk(attachment.format);
            depth_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
            depth_attachment.initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            depth_attachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            depth_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            depth_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE;

            depth_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            depth_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;

            depth_attachment_reference.attachment = i;
            depth_attachment_reference.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

            has_depth = true;
        }
    }

    // If there is no color attachment add surface format to write to swapchain.
    if (color_attachment_references.size() == 0) {
        auto surface = VulkanGraphicsContext::Get()->GetSurface();

        VkAttachmentDescription color_attachment {};
        color_attachment.format = surface->GetVkSurfaceFormat().format;
        color_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
        color_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        color_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        color_attachment.initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color_attachment.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;

        attachments.insert(attachments.begin(), color_attachment);

        auto& color_attachment_reference = color_attachment_references.emplace_back();
        color_attachment_reference.attachment = 0;
        color_attachment_reference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        // push forward
        depth_attachment_reference.attachment++;
    }

    VkSubpassDescription subpass {};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = color_attachment_references.size();
    subpass.pColorAttachments = color_attachment_references.data();
    if (has_depth)
        subpass.pDepthStencilAttachment = &depth_attachment_reference;

    VkSubpassDependency dependency {};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    if (has_depth) {
        dependency.srcStageMask |= VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        dependency.dstStageMask |= VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        dependency.dstAccessMask |= VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    }

    VkRenderPassCreateInfo render_pass_info {};
    render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    render_pass_info.attachmentCount = attachments.size();
    render_pass_info.pAttachments = attachments.data();
    render_pass_info.subpassCount = 1;
    render_pass_info.pSubpasses = &subpass;
    render_pass_info.dependencyCount = 1;
    render_pass_info.pDependencies = &dependency;

    VK_CHECK_RESULT(vkCreateRenderPass(device->GetVkDevice(), &render_pass_info, nullptr, &m_RenderPass));

    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_RENDER_PASS, (uint64_t)m_RenderPass, spec.name);
}

VulkanRenderPass::~VulkanRenderPass()
{
}

void VulkanRenderPass::Destroy()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    if (m_RenderPass)
        vkDestroyRenderPass(device->GetVkDevice(), m_RenderPass, nullptr);
}

}
