#pragma once

#include "gl_common.h"
#include "core/renderer/render_pass.h"

namespace Tabby {

class GLRenderPass : public RenderPass {
public:
    GLRenderPass(const RenderPassSpecification& spec);
    ~GLRenderPass();

    void Destroy() override;

    const RenderPassSpecification& GetSpecification() const override { return m_Specification; }

private:
    RenderPassSpecification m_Specification;
};

}
