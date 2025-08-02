#include "gl_render_pass.h"

#include "gl_graphics_context.h"

namespace Tabby {

GLRenderPass::GLRenderPass(const RenderPassSpecification& spec)
    : m_Specification(spec)
{
}

GLRenderPass::~GLRenderPass()
{
}

void GLRenderPass::Destroy()
{
}

}
