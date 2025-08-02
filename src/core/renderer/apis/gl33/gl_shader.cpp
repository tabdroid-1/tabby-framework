#include "gl_shader.h"

#include "gl_pipeline.h"
#include "gl_graphics_context.h"

#include <spirv_reflect.h>
#include "../SPIRV-Cross/spirv_glsl.hpp"

namespace Tabby {

GLShader::GLShader(std::map<ShaderStage, std::vector<uint32_t>> binaries, std::filesystem::path path, const AssetHandle& id)
    : m_Path(path)
{
    m_Handle = id;

    for (const auto& [shader_stage, binary] : binaries) {
        spirv_cross::CompilerGLSL glsl(std::move(binary));

        spirv_cross::ShaderResources resources = glsl.get_shader_resources();
        // resources.uniform_buffers;
        // resources.stage_inputs;
        // resources.stage_outputs;
        // resources.separate_images;
        // resources.separate_samplers;
        // resources.push_constant_buffers;
        // resources.builtin_inputs;
        // resources.builtin_outputs;
        // resources.gl_plain_uniforms;

        for (auto& resource : resources.push_constant_buffers) {
            unsigned set = glsl.get_decoration(resource.id, spv::DecorationDescriptorSet);
            unsigned binding = glsl.get_decoration(resource.id, spv::DecorationBinding);
            TB_CORE_INFO("Push constant '{}' at set = {}, binding = {}.", resource.name, set, binding);
        }

        for (auto& resource : resources.gl_plain_uniforms) {
            unsigned set = glsl.get_decoration(resource.id, spv::DecorationDescriptorSet);
            unsigned binding = glsl.get_decoration(resource.id, spv::DecorationBinding);
            TB_CORE_INFO("Uniform buffer '{}' at set = {}, binding = {}.", resource.name, set, binding);
        }

        for (auto& resource : resources.uniform_buffers) {
            unsigned set = glsl.get_decoration(resource.id, spv::DecorationDescriptorSet);
            unsigned binding = glsl.get_decoration(resource.id, spv::DecorationBinding);
            TB_CORE_INFO("Uniform buffer '{}' at set = {}, binding = {}.", resource.name, set, binding);
        }

        for (auto& resource : resources.sampled_images) {
            unsigned set = glsl.get_decoration(resource.id, spv::DecorationDescriptorSet);
            unsigned binding = glsl.get_decoration(resource.id, spv::DecorationBinding);
            TB_CORE_INFO("Sampled image '{}' at set = {}, binding = {}.", resource.name, set, binding);
        }

        spirv_cross::CompilerGLSL::Options options;
        options.version = 330;
        options.es = false;
        options.enable_420pack_extension = false;
        options.emit_push_constant_as_uniform_buffer = true;
        options.vertex.fixup_clipspace = false;
        glsl.set_common_options(options);

        std::string source = glsl.compile();

        switch (shader_stage) {
        case ShaderStage::VERTEX:
            m_Shaders[shader_stage] = glCreateShader(GL_VERTEX_SHADER);
            break;
        case ShaderStage::FRAGMENT:
            m_Shaders[shader_stage] = glCreateShader(GL_FRAGMENT_SHADER);
            break;

        default:
            TB_CORE_ASSERT(false);
        }
        const GLchar* gl_source = source.c_str();
        glShaderSource(m_Shaders[shader_stage], 1, &gl_source, 0);

        glCompileShader(m_Shaders[shader_stage]);

        GLint is_compiled = 0;
        glGetShaderiv(m_Shaders[shader_stage], GL_COMPILE_STATUS, &is_compiled);
        if (!is_compiled) {
            GLint length = 0;
            glGetShaderiv(m_Shaders[shader_stage], GL_INFO_LOG_LENGTH, &length);

            std::vector<GLchar> infoLog(length);
            glGetShaderInfoLog(m_Shaders[shader_stage], length, &length, &infoLog[0]);

            glDeleteShader(m_Shaders[shader_stage]);

            TB_CORE_ERROR("Shader compilation error for {}.", path.c_str());
            TB_CORE_ERROR("{}", infoLog.data());
            TB_CORE_ASSERT_TAGGED(false, "Shader compilation issue.");
        }
    }

    // create program to uniform indices
    uint32_t program = glCreateProgram();

    for (const auto [shader_stage, id] : m_Shaders)
        glAttachShader(program, id);

    glLinkProgram(program);

    GLint is_linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, (int*)&is_linked);

    if (!is_linked) {
        GLint max_length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &max_length);

        std::vector<GLchar> info_log(max_length);
        glGetProgramInfoLog(program, max_length, &max_length, &info_log[0]);

        glDeleteProgram(program);

        TB_CORE_ERROR("Reflection program linking error for {}!", path.string());
        TB_CORE_ERROR("{}", info_log.data());
        TB_CORE_ASSERT_TAGGED(false, "Shader linking issue");
        return;
    }

    m_PushConstant.binding = glGetUniformBlockIndex(program, m_PushConstant.name.c_str());

    for (const auto [shader_stage, id] : m_Shaders)
        glDetachShader(program, id);
}

GLShader::~GLShader()
{
}

void GLShader::Destroy()
{
    for (const auto& [shader_stage, id] : m_Shaders)
        glDeleteShader(id);
}

}
