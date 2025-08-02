#pragma once

#include "device_buffer_layout.h"
#include "render_pass.h"

namespace Tabby {

enum class PipelineType : uint8_t {
    GRAPHICS,
    COMPUTE,
};

enum class PipelineCullingMode : uint8_t {
    BACK,
    FRONT,
    NONE
};

enum class PipelineFrontFace : uint8_t {
    CLOCKWISE,
    COUNTER_CLOCKWISE
};

enum class PipelineTopology : uint8_t {
    TRIANGLES,
    LINES,
    POINTS
};

enum class PipelineFillMode : uint8_t {
    FILL,
    EDGE_ONLY
};

enum class PipelineSampleCount : uint8_t {
    SAMPLE_COUNT_1,
    SAMPLE_COUNT_2,
    SAMPLE_COUNT_4,
    SAMPLE_COUNT_8,
    SAMPLE_COUNT_16,
    SAMPLE_COUNT_32,
    SAMPLE_COUNT_64
};

enum class PipelineBlendFactor : uint8_t {
    ZERO, /**< 0 */
    ONE, /**< 1 */
    SRC_COLOR, /**< source color */
    ONE_MINUS_SRC_COLOR, /**< 1 - source color */
    DST_COLOR, /**< destination color */
    ONE_MINUS_DST_COLOR, /**< 1 - destination color */
    SRC_ALPHA, /**< source alpha */
    ONE_MINUS_SRC_ALPHA, /**< 1 - source alpha */
    DST_ALPHA, /**< destination alpha */
    ONE_MINUS_DST_ALPHA, /**< 1 - destination alpha */
    CONSTANT_COLOR, /**< blend constant */
    ONE_MINUS_CONSTANT_COLOR, /**< 1 - blend constant */
    SRC_ALPHA_SATURATE /**< min(source alpha, 1 - destination alpha) */
};

enum class PipelineBlendOp : uint8_t {
    ADD, /**< (source * source_factor) + (destination * destination_factor) */
    SUBTRACT, /**< (source * source_factor) - (destination * destination_factor) */
    REVERSE_SUBTRACT, /**< (destination * destination_factor) - (source * source_factor) */
    MIN, /**< min(source, destination) */
    MAX /**< max(source, destination) */
};

enum class PipelineColorComponent : uint8_t {
    R = BIT(0),
    G = BIT(1),
    B = BIT(2),
    A = BIT(3),
    RGB = BIT(0) | BIT(1) | BIT(2),
};

struct PipelineBlendState {
    bool color_blending_enable;
    PipelineBlendFactor src_color_blendfactor;
    PipelineBlendFactor dst_color_blendfactor;
    PipelineBlendOp color_blend_op;
    PipelineBlendFactor src_alpha_blendfactor;
    PipelineBlendFactor dst_alpha_blendfactor;
    PipelineBlendOp alpha_blend_op;
    uint32_t color_write_mask;

    bool operator==(const PipelineBlendState& other) const
    {
        bool result = true;
        result &= color_blending_enable == other.color_blending_enable;
        result &= src_color_blendfactor == other.src_color_blendfactor;
        result &= dst_color_blendfactor == other.dst_color_blendfactor;
        result &= color_blend_op == other.color_blend_op;
        result &= src_alpha_blendfactor == other.src_alpha_blendfactor;
        result &= dst_alpha_blendfactor == other.dst_alpha_blendfactor;
        result &= alpha_blend_op == other.alpha_blend_op;
        result &= color_write_mask == other.color_write_mask;
        return result;
    };
};

struct PipelineSpecification {
    std::string name;
    DeviceBufferLayout input_layout;
    Shared<Shader> shader;
    Shared<RenderPass> render_pass;
    float line_width;
    PipelineType type;
    PipelineCullingMode culling_mode;
    PipelineFrontFace front_face;
    PipelineTopology topology;
    PipelineFillMode fill_mode;
    PipelineSampleCount sample_count;
    PipelineBlendState blend_state;
    bool primitive_restart_enable;
    bool depth_test_enable;
    bool multisampling_enable;

    static PipelineSpecification Default()
    {
        PipelineSpecification spec = {};
        spec.name = "";
        spec.shader = nullptr;
        spec.render_pass = nullptr;
        spec.line_width = 1.0f;
        spec.type = PipelineType::GRAPHICS;
        spec.culling_mode = PipelineCullingMode::BACK;
        spec.front_face = PipelineFrontFace::CLOCKWISE;
        spec.topology = PipelineTopology::TRIANGLES;
        spec.fill_mode = PipelineFillMode::FILL;
        spec.primitive_restart_enable = false;
        spec.depth_test_enable = true;
        spec.multisampling_enable = false;
        spec.sample_count = PipelineSampleCount::SAMPLE_COUNT_1;
        spec.blend_state = {
            .color_blending_enable = true,
            .src_color_blendfactor = PipelineBlendFactor::SRC_ALPHA,
            .dst_color_blendfactor = PipelineBlendFactor::ONE_MINUS_SRC_ALPHA,
            .color_blend_op = PipelineBlendOp::ADD,
            .src_alpha_blendfactor = PipelineBlendFactor::ONE,
            .dst_alpha_blendfactor = PipelineBlendFactor::ZERO,
            .alpha_blend_op = PipelineBlendOp::ADD,
            .color_write_mask = (uint32_t)PipelineColorComponent::RGB | (uint32_t)PipelineColorComponent::A,
        };

        return spec;
    }

    bool operator==(const PipelineSpecification& other) const
    {
        bool result = true;
        result &= shader == other.shader;
        result &= line_width == other.line_width;
        result &= type == other.type;
        result &= culling_mode == other.culling_mode;
        result &= front_face == other.front_face;
        result &= topology == other.topology;
        result &= fill_mode == other.fill_mode;
        result &= blend_state == other.blend_state;
        result &= depth_test_enable == other.depth_test_enable;
        result &= sample_count == other.sample_count;

        return result;
    }
};

class Pipeline {
public:
    static Shared<Pipeline> Create(const PipelineSpecification& spec);
    virtual void Destroy() = 0;

    virtual const PipelineSpecification& GetSpecification() const = 0;
    UUID GetID() const { return m_ID; }

protected:
    UUID m_ID;
};

}
