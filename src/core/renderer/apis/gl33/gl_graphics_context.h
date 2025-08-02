#include "gl_common.h"

#include "core/renderer/graphics_context.h"
#include "core/renderer/renderer.h"

#include "gl_debug_util.h"

namespace Tabby {

class GLGraphicsContext : public GraphicsContext {
public:
    GLGraphicsContext() { }
    GLGraphicsContext(const RendererConfig& config);
    ~GLGraphicsContext();
    void Destroy() override;

    Shared<GLDebugUtils> GetDebugUtils();

private:
    inline static GLGraphicsContext* s_Instance;

    Shared<GLDebugUtils> m_DebugUtils;
};

}
