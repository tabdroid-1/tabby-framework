#pragma once

#include "gl_common.h"
#include "core/renderer/shader.h"

namespace Tabby {

class GLShader : public Shader {
public:
    GLShader(std::map<ShaderStage, std::vector<uint32_t>> binaries, std::filesystem::path path, const AssetHandle& id);
    ~GLShader();

    void Destroy() override;

    const std::unordered_map<ShaderStage, uint32_t> GetGLShaders() { return m_Shaders; }

private:
    struct PushConstant {
        std::string name = "";
        uint16_t binding = 0;
    };

private:
    std::filesystem::path m_Path;

    std::unordered_map<ShaderStage, uint32_t> m_Shaders;

    PushConstant m_PushConstant;
};

}
