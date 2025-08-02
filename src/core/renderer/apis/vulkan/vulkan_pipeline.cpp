#include "vulkan_pipeline.h"
#include "vulkan_graphics_context.h"
#include "vulkan_render_pass.h"
#include "vulkan_shader.h"
#include "vulkan_image.h"

namespace Tabby {

constexpr VkFormat convertVk(const DeviceDataType& type)
{
    switch (type) {
    case DeviceDataType::INT:
        return VK_FORMAT_R32_SINT;
    case DeviceDataType::INT2:
        return VK_FORMAT_R32G32_SINT;
    case DeviceDataType::INT3:
        return VK_FORMAT_R32G32B32_SINT;
    case DeviceDataType::INT4:
        return VK_FORMAT_R32G32B32A32_SINT;
    case DeviceDataType::FLOAT:
        return VK_FORMAT_R32_SFLOAT;
    case DeviceDataType::FLOAT2:
        return VK_FORMAT_R32G32_SFLOAT;
    case DeviceDataType::FLOAT3:
        return VK_FORMAT_R32G32B32_SFLOAT;
    case DeviceDataType::FLOAT4:
        return VK_FORMAT_R32G32B32A32_SFLOAT;
    case DeviceDataType::IMAT3:
        return VK_FORMAT_R32G32B32_SINT;
    case DeviceDataType::IMAT4:
        return VK_FORMAT_R32G32B32A32_SINT;
    case DeviceDataType::MAT3:
        return VK_FORMAT_R32G32B32_SFLOAT;
    case DeviceDataType::MAT4:
        return VK_FORMAT_R32G32B32A32_SFLOAT;
    default:
        TB_CORE_ASSERT(false);
        return VK_FORMAT_R32_SINT;
    }
}

constexpr VkPrimitiveTopology convertVk(const PipelineTopology& topology)
{
    switch (topology) {
    case PipelineTopology::TRIANGLES:
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    case PipelineTopology::LINES:
        return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    case PipelineTopology::POINTS:
        return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
    default:
        TB_CORE_ASSERT(false);
        return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    }
}

constexpr VkPolygonMode convertVk(const PipelineFillMode& mode)
{
    switch (mode) {
    case PipelineFillMode::FILL:
        return VK_POLYGON_MODE_FILL;
    case PipelineFillMode::EDGE_ONLY:
        return VK_POLYGON_MODE_LINE;
    default:
        TB_CORE_ASSERT(false);
        return VK_POLYGON_MODE_FILL;
    }
}

constexpr VkCullModeFlagBits convertVk(const PipelineCullingMode& mode)
{
    switch (mode) {
    case PipelineCullingMode::BACK:
        return VK_CULL_MODE_BACK_BIT;
    case PipelineCullingMode::FRONT:
        return VK_CULL_MODE_FRONT_BIT;
    case PipelineCullingMode::NONE:
        return VK_CULL_MODE_NONE;
    default:
        TB_CORE_ASSERT(false);
        return VK_CULL_MODE_BACK_BIT;
    }
}

constexpr VkFrontFace convertVk(const PipelineFrontFace face)
{
    switch (face) {
    case PipelineFrontFace::CLOCKWISE:
        return VK_FRONT_FACE_CLOCKWISE;
    case PipelineFrontFace::COUNTER_CLOCKWISE:
        return VK_FRONT_FACE_COUNTER_CLOCKWISE;
    default:
        TB_CORE_ASSERT(false);
        return VK_FRONT_FACE_CLOCKWISE;
    }
}

constexpr VkSampleCountFlagBits convertVk(const PipelineSampleCount sample)
{
    switch (sample) {
    case PipelineSampleCount::SAMPLE_COUNT_1:
        return VK_SAMPLE_COUNT_1_BIT;
    case PipelineSampleCount::SAMPLE_COUNT_2:
        return VK_SAMPLE_COUNT_2_BIT;
    case PipelineSampleCount::SAMPLE_COUNT_4:
        return VK_SAMPLE_COUNT_4_BIT;
    case PipelineSampleCount::SAMPLE_COUNT_8:
        return VK_SAMPLE_COUNT_8_BIT;
    case PipelineSampleCount::SAMPLE_COUNT_16:
        return VK_SAMPLE_COUNT_16_BIT;
    case PipelineSampleCount::SAMPLE_COUNT_32:
        return VK_SAMPLE_COUNT_32_BIT;
    case PipelineSampleCount::SAMPLE_COUNT_64:
        return VK_SAMPLE_COUNT_64_BIT;
    default:
        TB_CORE_ASSERT(false);
        return VK_SAMPLE_COUNT_FLAG_BITS_MAX_ENUM;
    }
}

constexpr PipelineSampleCount convertVk(const VkSampleCountFlagBits sample)
{
    switch (sample) {
    case VK_SAMPLE_COUNT_1_BIT:
        return PipelineSampleCount::SAMPLE_COUNT_1;
    case VK_SAMPLE_COUNT_2_BIT:
        return PipelineSampleCount::SAMPLE_COUNT_2;
    case VK_SAMPLE_COUNT_4_BIT:
        return PipelineSampleCount::SAMPLE_COUNT_4;
    case VK_SAMPLE_COUNT_8_BIT:
        return PipelineSampleCount::SAMPLE_COUNT_8;
    case VK_SAMPLE_COUNT_16_BIT:
        return PipelineSampleCount::SAMPLE_COUNT_16;
    case VK_SAMPLE_COUNT_32_BIT:
        return PipelineSampleCount::SAMPLE_COUNT_32;
    case VK_SAMPLE_COUNT_64_BIT:
        return PipelineSampleCount::SAMPLE_COUNT_64;
    default:
        TB_CORE_ASSERT(false);
        return (PipelineSampleCount)0;
    }
}

constexpr VkBlendFactor convertVk(const PipelineBlendFactor factor)
{
    switch (factor) {
    case PipelineBlendFactor::ZERO:
        return VK_BLEND_FACTOR_ZERO;
    case PipelineBlendFactor::ONE:
        return VK_BLEND_FACTOR_ONE;
    case PipelineBlendFactor::ONE_MINUS_SRC_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
    case PipelineBlendFactor::DST_COLOR:
        return VK_BLEND_FACTOR_DST_COLOR;
    case PipelineBlendFactor::ONE_MINUS_DST_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
    case PipelineBlendFactor::SRC_ALPHA:
        return VK_BLEND_FACTOR_SRC_ALPHA;
    case PipelineBlendFactor::ONE_MINUS_SRC_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case PipelineBlendFactor::DST_ALPHA:
        return VK_BLEND_FACTOR_DST_ALPHA;
    case PipelineBlendFactor::ONE_MINUS_DST_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    case PipelineBlendFactor::CONSTANT_COLOR:
        return VK_BLEND_FACTOR_CONSTANT_COLOR;
    case PipelineBlendFactor::ONE_MINUS_CONSTANT_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
    case PipelineBlendFactor::SRC_ALPHA_SATURATE:
        return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
    default:
        TB_CORE_ASSERT(false);
        return (VkBlendFactor)0;
    }
}

constexpr VkBlendOp convertVk(const PipelineBlendOp op)
{
    switch (op) {
    case PipelineBlendOp::ADD:
        return VK_BLEND_OP_ADD;
    case PipelineBlendOp::SUBTRACT:
        return VK_BLEND_OP_SUBTRACT;
    case PipelineBlendOp::REVERSE_SUBTRACT:
        return VK_BLEND_OP_REVERSE_SUBTRACT;
    case PipelineBlendOp::MIN:
        return VK_BLEND_OP_MIN;
    case PipelineBlendOp::MAX:
        return VK_BLEND_OP_MAX;
    default:
        TB_CORE_ASSERT(false);
        return (VkBlendOp)0;
    }
}

constexpr VkColorComponentFlags convertColorMaskVk(const uint32_t component)
{
    VkColorComponentFlags mask = 0;

    if (component & (uint32_t)PipelineColorComponent::R)
        mask |= VK_COLOR_COMPONENT_R_BIT;
    if (component & (uint32_t)PipelineColorComponent::G)
        mask |= VK_COLOR_COMPONENT_G_BIT;
    if (component & (uint32_t)PipelineColorComponent::B)
        mask |= VK_COLOR_COMPONENT_B_BIT;
    if (component & (uint32_t)PipelineColorComponent::A)
        mask |= VK_COLOR_COMPONENT_A_BIT;

    return mask;
}

VulkanPipeline::VulkanPipeline(const PipelineSpecification& spec)
    : m_Specification(spec)
{
    switch (spec.type) {
    case PipelineType::GRAPHICS:
        CreateGraphics();
        break;
    case PipelineType::COMPUTE:
        CreateCompute();
        break;
    default:
        TB_CORE_ASSERT(false);
        break;
    }

    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_PIPELINE, (uint64_t)m_Pipeline, spec.name);
    VulkanGraphicsContext::Get()->GetDebugUtils()->SetObjectLabel(VK_OBJECT_TYPE_PIPELINE_LAYOUT, (uint64_t)m_PipelineLayout, fmt::format("{}_layout", spec.name));
}

VulkanPipeline::~VulkanPipeline()
{
}

void VulkanPipeline::Destroy()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();
    if (m_Pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(device->GetVkDevice(), m_Pipeline, nullptr);
        m_Pipeline = VK_NULL_HANDLE;
    }

    if (m_PipelineLayout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device->GetVkDevice(), m_PipelineLayout, nullptr);
        m_PipelineLayout = VK_NULL_HANDLE;
    }
}

void VulkanPipeline::CreateGraphics()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();
    auto render_pass = ShareAs<VulkanRenderPass>(m_Specification.render_pass);

    VkPhysicalDeviceFeatures device_features;
    vkGetPhysicalDeviceFeatures(device->GetPhysicalDevice()->GetVkPhysicalDevice(), &device_features);

    // ==================
    // Vertex input state

    VkVertexInputBindingDescription vertex_input_binding = {};
    vertex_input_binding.binding = 0;
    vertex_input_binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    vertex_input_binding.stride = m_Specification.input_layout.GetStride();
    std::vector<VkVertexInputAttributeDescription> vertex_input_attributes;

    VkPipelineVertexInputStateCreateInfo vertex_input_state = {};
    vertex_input_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    if (m_Specification.input_layout.GetStride()) {

        // Computing locations
        int previous_location_width = 0;
        for (const auto& element : m_Specification.input_layout.GetElements()) {
            uint32_t location;
            float location_compute_result = (float)element.size / 16.0f;
            if (location_compute_result <= 1.0f) {
                location = previous_location_width;
                previous_location_width += 1;
            } else {
                location = previous_location_width;
                previous_location_width += location_compute_result;
            }

            vertex_input_attributes.push_back({ .location = location,
                .binding = 0,
                .format = convertVk(element.format),
                .offset = element.offset });
        }

        vertex_input_state.vertexBindingDescriptionCount = 1;
        vertex_input_state.pVertexBindingDescriptions = &vertex_input_binding;
        vertex_input_state.pVertexAttributeDescriptions = vertex_input_attributes.data();
        vertex_input_state.vertexAttributeDescriptionCount = vertex_input_attributes.size();
    } else {
        vertex_input_state.vertexBindingDescriptionCount = 0;
        vertex_input_state.pVertexBindingDescriptions = nullptr;
        vertex_input_state.vertexAttributeDescriptionCount = 0;
        vertex_input_state.pVertexAttributeDescriptions = nullptr;
    }

    VkPipelineInputAssemblyStateCreateInfo input_assembly_state = {};
    input_assembly_state.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    input_assembly_state.topology = convertVk(m_Specification.topology);
    input_assembly_state.primitiveRestartEnable = m_Specification.primitive_restart_enable;

    VkDynamicState dynamic_states[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynamic_state = {};
    dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic_state.pDynamicStates = dynamic_states;
    dynamic_state.dynamicStateCount = 2;

    VkPipelineRasterizationStateCreateInfo rasterization_state = {};
    rasterization_state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterization_state.depthClampEnable = VK_FALSE;
    rasterization_state.rasterizerDiscardEnable = VK_FALSE;
    rasterization_state.polygonMode = m_Specification.fill_mode == PipelineFillMode::FILL ? VK_POLYGON_MODE_FILL : VK_POLYGON_MODE_LINE;
    rasterization_state.lineWidth = m_Specification.line_width;
    rasterization_state.cullMode = convertVk(m_Specification.culling_mode);
    rasterization_state.frontFace = convertVk(m_Specification.front_face);

    UIntVector2 current_swapchain_extent = VulkanGraphicsContext::Get()->GetSwapchain()->GetSpecification().extent;
    VkViewport viewport = {};
    viewport = { 0, (float)current_swapchain_extent.y, (float)current_swapchain_extent.x, (float)-current_swapchain_extent.y, 0.0f, 1.0f };

    VkRect2D scissor = {};
    scissor.extent = { current_swapchain_extent.x, current_swapchain_extent.y };
    scissor.offset = { 0, 0 };

    VkPipelineViewportStateCreateInfo viewport_state = {};
    viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.pViewports = &viewport;
    viewport_state.scissorCount = 1;
    viewport_state.pScissors = &scissor;

    std::vector<VkPipelineColorBlendAttachmentState> blend_states;
    blend_states.reserve(render_pass->GetSpecification().attachments.size());

    for (int i = 0; i < render_pass->GetSpecification().attachments.size(); i++) {

        if (render_pass->GetSpecification().attachments[i].usage == ImageUsage::DEPTH_BUFFER)
            continue;

        VkFormatProperties formatProperties;
        vkGetPhysicalDeviceFormatProperties(device->GetPhysicalDevice()->GetVkPhysicalDevice(), convertVk(render_pass->GetSpecification().attachments[i].format), &formatProperties);
        VkPipelineColorBlendAttachmentState blend_state {};

        if (formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT)
            blend_state.blendEnable = m_Specification.blend_state.color_blending_enable;

        blend_state.srcColorBlendFactor = convertVk(m_Specification.blend_state.src_color_blendfactor);
        blend_state.dstColorBlendFactor = convertVk(m_Specification.blend_state.dst_color_blendfactor);
        blend_state.colorBlendOp = convertVk(m_Specification.blend_state.color_blend_op);
        blend_state.srcAlphaBlendFactor = convertVk(m_Specification.blend_state.src_color_blendfactor);
        blend_state.dstAlphaBlendFactor = convertVk(m_Specification.blend_state.src_color_blendfactor);
        blend_state.alphaBlendOp = convertVk(m_Specification.blend_state.alpha_blend_op);
        blend_state.colorWriteMask = convertColorMaskVk(m_Specification.blend_state.color_write_mask);

        blend_states.push_back(blend_state);
    }

    blend_states.shrink_to_fit();

    VkPipelineColorBlendStateCreateInfo color_blend_state = {};
    color_blend_state.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blend_state.attachmentCount = blend_states.size();
    color_blend_state.pAttachments = blend_states.data();
    color_blend_state.logicOpEnable = VK_FALSE;
    color_blend_state.logicOp = VK_LOGIC_OP_COPY;

    VkPipelineDepthStencilStateCreateInfo depth_stencil_state = {};
    depth_stencil_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth_stencil_state.depthTestEnable = m_Specification.depth_test_enable;
    depth_stencil_state.depthWriteEnable = m_Specification.depth_test_enable;
    depth_stencil_state.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
    depth_stencil_state.depthBoundsTestEnable = VK_FALSE;
    depth_stencil_state.stencilTestEnable = VK_FALSE;

    uint32_t supported_multisampling_flags = device->GetPhysicalDevice()->GetProperties().limits.framebufferColorSampleCounts;

    if (!(supported_multisampling_flags & convertVk(m_Specification.sample_count))) {
        PipelineSampleCount max_supported_multisampling = PipelineSampleCount::SAMPLE_COUNT_1;
        for (uint32_t i = (supported_multisampling_flags >> 1); i != 0; i >>= 1)
            max_supported_multisampling = convertVk((VkSampleCountFlagBits)(BIT(i)));

        TB_CORE_WARN("Requested to create pipeline \"{0}\" with multisample count \"{1}\". Setting maximum supported multisample count ({2})",
            m_Specification.name, (uint)m_Specification.sample_count, (uint)max_supported_multisampling);

        m_Specification.sample_count = max_supported_multisampling;
    }

    VkPipelineMultisampleStateCreateInfo multisample_state = {};
    multisample_state.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    if (device_features.sampleRateShading) {
        multisample_state.sampleShadingEnable = m_Specification.multisampling_enable;
        multisample_state.rasterizationSamples = convertVk(m_Specification.sample_count);
    } else {
        multisample_state.sampleShadingEnable = false;
    }

    Shared<VulkanShader> vk_shader = ShareAs<VulkanShader>(m_Specification.shader);
    std::vector<VkDescriptorSetLayout> descriptor_set_layouts = vk_shader->GetLayouts();
    std::vector<VkPushConstantRange> push_constant_ranges = vk_shader->GetRanges();

    VkPipelineLayoutCreateInfo pipeline_layout_create_info = {};
    pipeline_layout_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipeline_layout_create_info.setLayoutCount = descriptor_set_layouts.size();
    pipeline_layout_create_info.pSetLayouts = descriptor_set_layouts.data();
    pipeline_layout_create_info.pushConstantRangeCount = push_constant_ranges.size();
    pipeline_layout_create_info.pPushConstantRanges = push_constant_ranges.data();

    VK_CHECK_RESULT(vkCreatePipelineLayout(device->GetVkDevice(), &pipeline_layout_create_info, nullptr, &m_PipelineLayout));

    std::vector<VkPipelineShaderStageCreateInfo> stage_infos = vk_shader->GetCreateInfos();

    VkGraphicsPipelineCreateInfo graphics_pipeline_create_info = {};
    graphics_pipeline_create_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    graphics_pipeline_create_info.pStages = stage_infos.data();
    graphics_pipeline_create_info.stageCount = stage_infos.size();
    graphics_pipeline_create_info.pVertexInputState = &vertex_input_state;
    graphics_pipeline_create_info.pInputAssemblyState = &input_assembly_state;
    graphics_pipeline_create_info.pDynamicState = &dynamic_state;
    graphics_pipeline_create_info.pRasterizationState = &rasterization_state;
    graphics_pipeline_create_info.pColorBlendState = &color_blend_state;
    graphics_pipeline_create_info.pDepthStencilState = &depth_stencil_state;
    graphics_pipeline_create_info.pMultisampleState = &multisample_state;
    graphics_pipeline_create_info.layout = m_PipelineLayout;
    graphics_pipeline_create_info.pViewportState = &viewport_state;
    graphics_pipeline_create_info.renderPass = render_pass->GetVkRenderPass();

    VkResult result = vkCreateGraphicsPipelines(device->GetVkDevice(), VK_NULL_HANDLE, 1, &graphics_pipeline_create_info, nullptr, &m_Pipeline);
    if (result != VK_SUCCESS) {
        TB_CORE_ERROR("Failed to create pipeline \"{0}\".", m_Specification.name);
        return;
    }

    TB_CORE_TRACE("Pipeline \"{0}\" created successfully", m_Specification.name);
}

void VulkanPipeline::CreateCompute()
{
    auto device = VulkanGraphicsContext::Get()->GetDevice();

    Shared<VulkanShader> vk_shader = ShareAs<VulkanShader>(m_Specification.shader);
    std::vector<VkDescriptorSetLayout> descriptor_set_layouts = vk_shader->GetLayouts();
    std::vector<VkPushConstantRange> push_constant_ranges = vk_shader->GetRanges();

    VkPipelineLayoutCreateInfo pipeline_layout_create_info = {};
    pipeline_layout_create_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipeline_layout_create_info.setLayoutCount = descriptor_set_layouts.size();
    pipeline_layout_create_info.pSetLayouts = descriptor_set_layouts.data();
    pipeline_layout_create_info.pushConstantRangeCount = push_constant_ranges.size();
    pipeline_layout_create_info.pPushConstantRanges = push_constant_ranges.data();

    VK_CHECK_RESULT(vkCreatePipelineLayout(device->GetVkDevice(), &pipeline_layout_create_info, nullptr, &m_PipelineLayout));

    std::vector<VkPipelineShaderStageCreateInfo> stage_create_info = vk_shader->GetCreateInfos();

    VkComputePipelineCreateInfo compute_pipeline_create_info = {};
    compute_pipeline_create_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    compute_pipeline_create_info.layout = m_PipelineLayout;
    compute_pipeline_create_info.stage = stage_create_info[0];

    VkResult result = vkCreateComputePipelines(device->GetVkDevice(), VK_NULL_HANDLE, 1, &compute_pipeline_create_info, nullptr, &m_Pipeline);
    if (result != VK_SUCCESS) {
        TB_CORE_ERROR("Failed to create pipeline \"{0}\".", m_Specification.name);
        return;
    }

    TB_CORE_TRACE("Pipeline \"{0}\" created successfully", m_Specification.name);
}

}
