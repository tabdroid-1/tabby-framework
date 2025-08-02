#include "vulkan_renderer_api.h"

#include "vulkan_pipeline.h"
#include "vulkan_render_pass.h"
#include "vulkan_device_buffer.h"
#include "vulkan_descriptor_set.h"
#include "ui/vulkan_imgui_renderer.h"
#include "core/app/application.h"

#include <imgui.h>
#include "backends/imgui_impl_vulkan.h"

namespace Tabby {

VulkanRendererAPI::VulkanRendererAPI(const RendererConfig& config)
    : m_RendererConfig(config)
{
    auto main_window = Application::Get()->GetWindowManager()->GetWindow("main");

    m_GraphicsContext = CreateShared<VulkanGraphicsContext>(config);
    m_Device = m_GraphicsContext->GetDevice();
    m_Swapchain = m_GraphicsContext->GetSwapchain();
    m_FrameBufferPerFlight.resize(config.frames_in_flight, {});

    m_CmdBuffers.resize(config.frames_in_flight);
    for (auto& buf : m_CmdBuffers) {
        buf = CreateShared<VulkanDeviceCmdBuffer>();
    }

    if (s_DescriptorPool == VK_NULL_HANDLE) {
        uint32_t descriptor_count = UINT16_MAX * config.frames_in_flight;

        std::vector<VkDescriptorPoolSize> pool_sizes = {
            { VK_DESCRIPTOR_TYPE_SAMPLER, descriptor_count },
            { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, descriptor_count },
            { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, descriptor_count },
            { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, descriptor_count },
            { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, descriptor_count },
            { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, descriptor_count },
            { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, descriptor_count }
        };

        VkDescriptorPoolCreateInfo descriptor_pool_create_info = {};
        descriptor_pool_create_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        descriptor_pool_create_info.maxSets = 1000;
        descriptor_pool_create_info.poolSizeCount = pool_sizes.size();
        descriptor_pool_create_info.pPoolSizes = pool_sizes.data();
        descriptor_pool_create_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;

        vkCreateDescriptorPool(m_Device->GetVkDevice(), &descriptor_pool_create_info, nullptr, &s_DescriptorPool);
    }
}

VulkanRendererAPI::~VulkanRendererAPI()
{
    vkDeviceWaitIdle(m_Device->GetVkDevice());

    for (auto& cmd_buffer : m_CmdBuffers)
        cmd_buffer->Destroy();

    for (auto& framebuffers : m_FrameBufferPerFlight) {
        for (auto& framebuffer : framebuffers) {
            if (framebuffer)
                vkDestroyFramebuffer(m_Device->GetVkDevice(), framebuffer, nullptr);
        }
    }
    m_FrameBufferPerFlight[GetCurrentFrameIndex()].clear();

    vkDestroyDescriptorPool(m_Device->GetVkDevice(), s_DescriptorPool, nullptr);
}

void VulkanRendererAPI::ExecuteCurrentCommands()
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");
    // Execution code
    VkPipelineStageFlags stagemasks[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

    Shared<VulkanDeviceCmdBuffer> vk_cmd_buffer = ShareAs<VulkanDeviceCmdBuffer>(m_CurrentCmdBuffer);
    VkCommandBuffer raw_buffer = vk_cmd_buffer->GetVkCommandBuffer();
    auto acquire_semaphore = m_Swapchain->GetVkAcquireSemaphore();
    auto present_semaphore = m_Swapchain->GetVkPresentSemaphore();

    VkSubmitInfo submitinfo = {};
    submitinfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitinfo.commandBufferCount = 1;
    submitinfo.pCommandBuffers = &raw_buffer;
    submitinfo.waitSemaphoreCount = 1;
    submitinfo.pWaitSemaphores = &acquire_semaphore;
    submitinfo.pWaitDstStageMask = stagemasks;
    submitinfo.signalSemaphoreCount = 1;
    submitinfo.pSignalSemaphores = &present_semaphore;

    m_Mutex.lock();
    VK_CHECK_RESULT(vkQueueSubmit(m_Device->GetGraphicsQueue(), 1, &submitinfo, m_Swapchain->GetCurrentFence()));
    m_Mutex.unlock();
}

bool VulkanRendererAPI::BeginFrame()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    m_SkipFrame = !m_Swapchain->BeginFrame();
    if (m_SkipFrame)
        return false;

    m_CurrentCmdBuffer = m_CmdBuffers[m_Swapchain->GetCurrentFrameIndex()];
    m_CurrentCmdBuffer->Reset();
    m_CurrentCmdBuffer->Begin();

    for (auto& framebuffer : m_FrameBufferPerFlight[GetCurrentFrameIndex()]) {
        if (framebuffer)
            vkDestroyFramebuffer(device->GetVkDevice(), framebuffer, nullptr);
    }
    m_FrameBufferPerFlight[GetCurrentFrameIndex()].clear();

    return true;
}

void VulkanRendererAPI::EndFrame()
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");

    auto swapchain_image = ShareAs<VulkanImage>(m_Swapchain->GetCurrentImage());
    swapchain_image->SetLayout(
        m_CurrentCmdBuffer.get(),
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    m_CurrentCmdBuffer->End();

    this->ExecuteCurrentCommands();
    m_Swapchain->EndFrame();
}

void VulkanRendererAPI::BeginRender(Shared<RenderPass> render_pass, std::vector<Shared<Image>> attachments, Vector4 clear_color, UIntVector3 render_area, IntVector2 offset)
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");
    TB_CORE_ASSERT_TAGGED(!m_RenderPassActive, "Render pass already active.");
    TB_CORE_ASSERT_TAGGED(render_pass, "Provided render pass is null.");
    TB_CORE_ASSERT_TAGGED(render_pass->GetSpecification().attachments.size() == attachments.size(), "Render pass attachments count do not match provided attachments count.");

    Shared<VulkanRenderPass> vk_render_pass = ShareAs<VulkanRenderPass>(render_pass);

    bool has_render_target = false;
    std::vector<VkClearValue> clear_values;
    std::vector<VkImageView> attachment_views;
    clear_values.reserve(attachments.size());
    attachment_views.reserve(attachments.size());

    for (auto attachment : attachments) {
        Shared<VulkanImage> vk_target = ShareAs<VulkanImage>(attachment);
        ImageSpecification target_spec = vk_target->GetSpecification();

        VkClearValue clear_value = {};

        if (target_spec.usage == ImageUsage::RENDER_TARGET) {
            vk_target->SetLayout(m_CurrentCmdBuffer.get(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

            clear_value.color = { clear_color.r, clear_color.g, clear_color.b, clear_color.a };
            has_render_target = true;
        } else {
            vk_target->SetLayout(m_CurrentCmdBuffer.get(), VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);

            clear_value.color = { 0, 0, 0, 1 };
            clear_value.depthStencil = { 0.0f, 0 };
        }

        attachment_views.push_back(vk_target->GetVkImageView());
        clear_values.push_back(clear_value);
    }

    if (!has_render_target) {
        Shared<VulkanImage> swapchain_image = ShareAs<VulkanImage>(m_Swapchain->GetCurrentImage());

        VkClearValue clear_value = {};

        swapchain_image->SetLayout(m_CurrentCmdBuffer.get(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

        clear_value.color = { clear_color.r, clear_color.g, clear_color.b, clear_color.a };

        attachment_views.insert(attachment_views.begin(), swapchain_image->GetVkImageView());
        clear_values.insert(clear_values.begin(), clear_value);
    }

    // Create Framebuffer
    VkFramebufferCreateInfo framebuffer_create_info {};
    framebuffer_create_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebuffer_create_info.renderPass = vk_render_pass->GetVkRenderPass();
    framebuffer_create_info.attachmentCount = attachment_views.size();
    framebuffer_create_info.pAttachments = attachment_views.data();
    framebuffer_create_info.width = render_area.x;
    framebuffer_create_info.height = render_area.y;
    framebuffer_create_info.layers = render_area.z;

    VkFramebuffer& framebuffer = m_FrameBufferPerFlight[GetCurrentFrameIndex()].emplace_back(VK_NULL_HANDLE);
    VK_CHECK_RESULT(vkCreateFramebuffer(m_Device->GetVkDevice(), &framebuffer_create_info, nullptr, &framebuffer));

    // Start render pass
    VkRenderPassBeginInfo begin_info = {};
    begin_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    begin_info.renderArea = { { offset.x, offset.y }, { render_area.x, render_area.y } };
    begin_info.renderPass = vk_render_pass->GetVkRenderPass();
    begin_info.framebuffer = framebuffer;
    begin_info.clearValueCount = clear_values.size();
    begin_info.pClearValues = clear_values.data();

    VkRect2D scissor = { { 0, 0 }, { render_area.x, render_area.y } };

    VkViewport viewport {};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = (float)render_area.x;
    viewport.height = (float)render_area.y;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetScissor(m_CurrentCmdBuffer->GetVkCommandBuffer(), 0, 1, &scissor);
    vkCmdSetViewport(m_CurrentCmdBuffer->GetVkCommandBuffer(), 0, 1, &viewport);
    vkCmdBeginRenderPass(m_CurrentCmdBuffer->GetVkCommandBuffer(), &begin_info, VK_SUBPASS_CONTENTS_INLINE);

    m_CurrentRenderPassAttachments = attachments;

    m_RenderPassActive = true;
}

void VulkanRendererAPI::EndRender()
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");
    TB_CORE_ASSERT_TAGGED(m_RenderPassActive, "No active render pass.");

    vkCmdEndRenderPass(m_CurrentCmdBuffer->GetVkCommandBuffer());

    for (auto attachment : m_CurrentRenderPassAttachments) {
        Shared<VulkanImage> vk_target = ShareAs<VulkanImage>(attachment);
        ImageSpecification target_spec = vk_target->GetSpecification();

        if (vk_target->IsCreatedFromRaw())
            continue;

        vk_target->SetLayout(m_CurrentCmdBuffer.get(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }

    m_RenderPassActive = false;
}

void VulkanRendererAPI::BindBuffer(Shared<DeviceBuffer> buffer)
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");
    TB_CORE_ASSERT_TAGGED(m_RenderPassActive, "There is currently no active render pass!");
    TB_CORE_ASSERT_TAGGED(buffer, "Buffer is null");

    Shared<VulkanDeviceBuffer> vk_buffer = ShareAs<VulkanDeviceBuffer>(buffer);
    DeviceBufferSpecification buffer_spec = vk_buffer->GetSpecification();

    if (buffer_spec.buffer_usage == DeviceBufferUsage::INDEX_BUFFER) {
        IndexBufferData* index_buffer_info = (IndexBufferData*)vk_buffer->GetAdditionalData();
        VkIndexType index_type;

        if (buffer_spec.flags & (uint64_t)DeviceBufferFlags::INDEX_TYPE_UINT16)
            index_type = VK_INDEX_TYPE_UINT16;
        if (buffer_spec.flags & (uint64_t)DeviceBufferFlags::INDEX_TYPE_UINT32)
            index_type = VK_INDEX_TYPE_UINT32;

        vkCmdBindIndexBuffer(m_CurrentCmdBuffer->GetVkCommandBuffer(), vk_buffer->GetVkBuffer(), 0, index_type);
        m_BoundIndexBuffer = vk_buffer;
    } else if (buffer_spec.buffer_usage == DeviceBufferUsage::VERTEX_BUFFER) {
        VkDeviceSize offsets[] = { 0 };
        VkBuffer raw_vertex_buffer = vk_buffer->GetVkBuffer();
        vkCmdBindVertexBuffers(m_CurrentCmdBuffer->GetVkCommandBuffer(), 0, 1, &raw_vertex_buffer, offsets);
        m_BoundVertexBuffer = vk_buffer;
    }
}

void VulkanRendererAPI::DrawIndexed(Shared<Pipeline> pipeline, uint64_t index_count, uint64_t first_index, uint64_t first_vertex, uint64_t instance_count /* = 1 */, uint64_t first_instance /* = 0 */)
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");
    TB_CORE_ASSERT_TAGGED(m_RenderPassActive, "There is currently no active render pass!");
    TB_CORE_ASSERT_TAGGED(m_BoundIndexBuffer, "There is currently no bound index buffer!");

    auto vk_pipeline = ShareAs<VulkanPipeline>(pipeline);
    vkCmdBindPipeline(m_CurrentCmdBuffer->GetVkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, vk_pipeline->GetVkPipeline());

    vkCmdDrawIndexed(m_CurrentCmdBuffer->GetVkCommandBuffer(), index_count, instance_count, first_index, first_vertex, first_instance);

    m_BoundIndexBuffer = nullptr;
    m_BoundVertexBuffer = nullptr;
}

void VulkanRendererAPI::Draw(Shared<Pipeline> pipeline, uint64_t vertex_count, uint64_t first_vertex, uint64_t instance_count /* = 1 */, uint64_t first_instance /* = 0 */)
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");
    TB_CORE_ASSERT_TAGGED(m_RenderPassActive, "There is currently no active render pass!");

    auto vk_pipeline = ShareAs<VulkanPipeline>(pipeline);
    vkCmdBindPipeline(m_CurrentCmdBuffer->GetVkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, vk_pipeline->GetVkPipeline());

    vkCmdDraw(m_CurrentCmdBuffer->GetVkCommandBuffer(), vertex_count, instance_count, first_vertex, first_instance);

    m_BoundVertexBuffer = nullptr;
}

void VulkanRendererAPI::WaitDevice()
{
    vkDeviceWaitIdle(m_Device->GetVkDevice());
}

void VulkanRendererAPI::RenderImGui()
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");
    auto image = m_Swapchain->GetCurrentImage();
    auto render_pass = VulkanImGuiRenderer::GetRenderPass();

    BeginRender(
        render_pass,
        {},
        { 0.0f, 0.0f, 0.0f, 1.0f },
        image->GetSpecification().extent,
        { 0, 0 });

    ImGui::Render();
    ImDrawData* draw_data = ImGui::GetDrawData();
    ImGui_ImplVulkan_RenderDrawData(draw_data, m_CurrentCmdBuffer->GetVkCommandBuffer());
    EndRender();
}

std::vector<VkDescriptorSet> VulkanRendererAPI::AllocateDescriptorSets(VkDescriptorSetLayout layout, uint32_t count)
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    std::vector<VkDescriptorSet> sets(count);
    sets.resize(count);

    VkDescriptorSetAllocateInfo allocate_info = {};
    allocate_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocate_info.descriptorPool = s_DescriptorPool;
    allocate_info.descriptorSetCount = count;
    allocate_info.pSetLayouts = &layout;

    if (vkAllocateDescriptorSets(device->GetVkDevice(), &allocate_info, sets.data()) != VK_SUCCESS) {
        TB_CORE_ERROR("Failed to allocate descriptor set. Possible issue: too many allocated descriptor sets.");
        return std::vector<VkDescriptorSet>(0);
    };

    return sets;
}

void VulkanRendererAPI::FreeDescriptorSets(std::vector<VkDescriptorSet> sets)
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    VK_CHECK_RESULT(vkFreeDescriptorSets(device->GetVkDevice(), s_DescriptorPool, sets.size(), sets.data()));
}

void VulkanRendererAPI::PushConstant(Shared<Pipeline> pipeline, void* data, uint32_t data_size)
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");

    Buffer temp_buffer;
    temp_buffer.Allocate(data_size);
    memcpy(temp_buffer.Data, data, data_size);

    Shared<VulkanPipeline> vk_pipeline = ShareAs<VulkanPipeline>(pipeline);

    if (temp_buffer.Data && temp_buffer.Size) {
        vkCmdPushConstants(m_CurrentCmdBuffer->GetVkCommandBuffer(), vk_pipeline->GetVkPipelineLayout(), VK_SHADER_STAGE_ALL, 0, temp_buffer.Size, temp_buffer.Data);
    }

    temp_buffer.Release();
}

void VulkanRendererAPI::BindSet(Shared<DescriptorSet> set, Shared<Pipeline> pipeline, uint8_t index)
{
    TB_CORE_ASSERT_TAGGED(!m_SkipFrame, "Begin frame has returned false. Which means frame should be skiped.");

    PipelineSpecification pipeline_spec = pipeline->GetSpecification();
    Shared<VulkanPipeline> vk_pipeline = ShareAs<VulkanPipeline>(pipeline);
    Shared<VulkanDescriptorSet> vk_set = ShareAs<VulkanDescriptorSet>(set);
    VkDescriptorSet raw_set = vk_set->GetVkDescriptorSet();

    VkPipelineBindPoint bind_point;

    switch (pipeline_spec.type) {
    case PipelineType::GRAPHICS:
        bind_point = VK_PIPELINE_BIND_POINT_GRAPHICS;
        break;
    case PipelineType::COMPUTE:
        bind_point = VK_PIPELINE_BIND_POINT_COMPUTE;
        break;
    default:
        TB_CORE_ASSERT(false);
    }

    vkCmdBindDescriptorSets(m_CurrentCmdBuffer->GetVkCommandBuffer(), bind_point, vk_pipeline->GetVkPipelineLayout(), index, 1, &raw_set, 0, nullptr);
}

static std::unordered_map<UUID, VkDescriptorSet> imgui_image_descriptor_sets;

void VulkanRendererAPI::UnregisterImageImGui(Shared<Image> image)
{
    if (imgui_image_descriptor_sets.find(image->Handle) != imgui_image_descriptor_sets.end()) {
        ImGui_ImplVulkan_RemoveTexture(imgui_image_descriptor_sets[image->Handle]);
        imgui_image_descriptor_sets.erase(image->Handle);
    }
}

void VulkanRendererAPI::RenderImageImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip, uint32_t image_layer)
{
    Shared<VulkanImage> vk_image = ShareAs<VulkanImage>(image);
    Shared<VulkanImageSampler> vk_sampler = ShareAs<VulkanImageSampler>(sampler);
    if (imgui_image_descriptor_sets.find(image->Handle) == imgui_image_descriptor_sets.end()) {

        VkDescriptorSet imgui_image_id = ImGui_ImplVulkan_AddTexture(
            vk_sampler->GetVkSampler(),
            vk_image->GetVkImageView(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        imgui_image_descriptor_sets.emplace(image->Handle, imgui_image_id);
    }
    ImGui::Image((ImTextureID)imgui_image_descriptor_sets[image->Handle], { size.x, size.y }, { 0, (float)!flip }, { 1, (float)flip });
};

bool VulkanRendererAPI::RenderImageButtonImGui(Shared<Image> image, Shared<ImageSampler> sampler, Vector2 size, bool flip, uint32_t image_layer)
{
    Shared<VulkanImage> vk_image = ShareAs<VulkanImage>(image);
    Shared<VulkanImageSampler> vk_sampler = ShareAs<VulkanImageSampler>(sampler);
    if (imgui_image_descriptor_sets.find(image->Handle) == imgui_image_descriptor_sets.end()) {

        VkDescriptorSet imgui_image_id = ImGui_ImplVulkan_AddTexture(
            vk_sampler->GetVkSampler(),
            vk_image->GetVkImageView(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        imgui_image_descriptor_sets.emplace(image->Handle, imgui_image_id);
    }
    return ImGui::ImageButton("", (ImTextureID)imgui_image_descriptor_sets[image->Handle], { size.x, size.y }, { 0, (float)!flip }, { 1, (float)flip });
}

}
