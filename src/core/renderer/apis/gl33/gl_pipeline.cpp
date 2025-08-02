#include "gl_pipeline.h"
#include "gl_graphics_context.h"
#include "gl_shader.h"

namespace Tabby {

constexpr int convertGL(const DeviceDataType& type)
{
    switch (type) {
    case DeviceDataType::INT:
    case DeviceDataType::INT2:
    case DeviceDataType::INT3:
    case DeviceDataType::INT4:
    case DeviceDataType::IMAT3:
    case DeviceDataType::IMAT4:
        return GL_INT;

    case DeviceDataType::FLOAT:
    case DeviceDataType::FLOAT2:
    case DeviceDataType::FLOAT3:
    case DeviceDataType::FLOAT4:
    case DeviceDataType::MAT3:
    case DeviceDataType::MAT4:
        return GL_FLOAT;

    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

constexpr int convertGL(const PipelineTopology& topology)
{
    switch (topology) {
    case PipelineTopology::TRIANGLES:
        return GL_TRIANGLES;
    case PipelineTopology::LINES:
        return GL_LINES;
    case PipelineTopology::POINTS:
        return GL_POINTS;
    default:
        TB_CORE_ASSERT(false);
        return GL_TRIANGLES;
    }
}

constexpr int convertGL(const PipelineFillMode& mode)
{
    switch (mode) {
    case PipelineFillMode::FILL:
        return GL_FILL;
    case PipelineFillMode::EDGE_ONLY:
        return GL_LINE;
    default:
        TB_CORE_ASSERT(false);
        return GL_FILL;
    }
}

constexpr int convertGL(const PipelineCullingMode& mode)
{
    switch (mode) {
    case PipelineCullingMode::BACK:
        return GL_BACK;
    case PipelineCullingMode::FRONT:
        return GL_FRONT;
    case PipelineCullingMode::NONE:
        return 0;
    default:
        TB_CORE_ASSERT(false);
        return GL_BACK;
    }
}

constexpr int convertGL(const PipelineFrontFace face)
{
    switch (face) {
    case PipelineFrontFace::CLOCKWISE:
        return GL_CW;
    case PipelineFrontFace::COUNTER_CLOCKWISE:
        return GL_CCW;
    default:
        TB_CORE_ASSERT(false);
        return GL_CCW;
    }
}

constexpr int convertSampleCount(const PipelineSampleCount sample)
{
    switch (sample) {
    case PipelineSampleCount::SAMPLE_COUNT_1:
        return 1;
    case PipelineSampleCount::SAMPLE_COUNT_2:
        return 2;
    case PipelineSampleCount::SAMPLE_COUNT_4:
        return 4;
    case PipelineSampleCount::SAMPLE_COUNT_8:
        return 8;
    case PipelineSampleCount::SAMPLE_COUNT_16:
        return 16;
    case PipelineSampleCount::SAMPLE_COUNT_32:
        return 32;
    case PipelineSampleCount::SAMPLE_COUNT_64:
        return 64;
    default:
        TB_CORE_ASSERT(false);
        return 1;
    }
}

constexpr int convertGL(const PipelineBlendFactor factor)
{
    switch (factor) {
    case PipelineBlendFactor::ZERO:
        return GL_ZERO;
    case PipelineBlendFactor::ONE:
        return GL_ONE;
    case PipelineBlendFactor::ONE_MINUS_SRC_COLOR:
        return GL_ONE_MINUS_SRC_COLOR;
    case PipelineBlendFactor::DST_COLOR:
        return GL_DST_COLOR;
    case PipelineBlendFactor::ONE_MINUS_DST_COLOR:
        return GL_ONE_MINUS_DST_COLOR;
    case PipelineBlendFactor::SRC_ALPHA:
        return GL_SRC_ALPHA;
    case PipelineBlendFactor::ONE_MINUS_SRC_ALPHA:
        return GL_ONE_MINUS_SRC_ALPHA;
    case PipelineBlendFactor::DST_ALPHA:
        return GL_DST_ALPHA;
    case PipelineBlendFactor::ONE_MINUS_DST_ALPHA:
        return GL_ONE_MINUS_DST_ALPHA;
    case PipelineBlendFactor::CONSTANT_COLOR:
        return GL_CONSTANT_COLOR;
    case PipelineBlendFactor::ONE_MINUS_CONSTANT_COLOR:
        return GL_ONE_MINUS_CONSTANT_COLOR;
    case PipelineBlendFactor::SRC_ALPHA_SATURATE:
        return GL_SRC_ALPHA_SATURATE;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

constexpr GLenum convertGL(const PipelineBlendOp op)
{
    switch (op) {
    case PipelineBlendOp::ADD:
        return GL_FUNC_ADD;
    case PipelineBlendOp::SUBTRACT:
        return GL_FUNC_SUBTRACT;
    case PipelineBlendOp::REVERSE_SUBTRACT:
        return GL_FUNC_REVERSE_SUBTRACT;
    case PipelineBlendOp::MIN:
        return GL_MIN;
    case PipelineBlendOp::MAX:
        return GL_MAX;
    default:
        TB_CORE_ASSERT(false);
        return 0;
    }
}

constexpr GLColorMask convertColorMask(uint32_t component)
{
    return {
        (component & (uint32_t)PipelineColorComponent::R) != 0,
        (component & (uint32_t)PipelineColorComponent::G) != 0,
        (component & (uint32_t)PipelineColorComponent::B) != 0,
        (component & (uint32_t)PipelineColorComponent::A) != 0
    };
}

GLPipeline::GLPipeline(const PipelineSpecification& spec)
    : m_Specification(spec)
{
    switch (spec.type) {
    case PipelineType::GRAPHICS:
        break;
    case PipelineType::COMPUTE:
        TB_CORE_ASSERT(false);
        break;
    default:
        TB_CORE_ASSERT(false);
        break;
    }

    Shared<GLShader> gl_shader = ShareAs<GLShader>(m_Specification.shader);

    m_Program = glCreateProgram();

    for (const auto [shader_stage, id] : gl_shader->GetGLShaders())
        glAttachShader(m_Program, id);

    glLinkProgram(m_Program);

    GLint is_linked = 0;
    glGetProgramiv(m_Program, GL_LINK_STATUS, (int*)&is_linked);

    if (!is_linked) {
        GLint max_length = 0;
        glGetProgramiv(m_Program, GL_INFO_LOG_LENGTH, &max_length);

        std::vector<GLchar> info_log(max_length);
        glGetProgramInfoLog(m_Program, max_length, &max_length, &info_log[0]);

        glDeleteProgram(m_Program);

        TB_CORE_ERROR("Linking shader error for {}!", m_Specification.name);
        TB_CORE_ERROR("{}", info_log.data());
        TB_CORE_ASSERT_TAGGED(false, "Shader linking issue");
        return;
    }

    for (const auto [shader_stage, id] : gl_shader->GetGLShaders())
        glDetachShader(m_Program, id);
}

GLPipeline::~GLPipeline()
{
}

void GLPipeline::Destroy()
{
    glDeleteProgram(m_Program);
}

}
