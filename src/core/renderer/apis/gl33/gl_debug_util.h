#pragma once

#include "gl_common.h"

namespace Tabby {

class GLDebugUtils {
public:
    GLDebugUtils();
    ~GLDebugUtils();

    void SetObjectLabel(GLenum object_type, GLuint object_id, const std::string& name);

    void Destroy();

private:
    bool m_HasDebugSupport = false;
};
}
