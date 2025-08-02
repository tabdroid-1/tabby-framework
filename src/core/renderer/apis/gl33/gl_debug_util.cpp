#include "gl_debug_util.h"

namespace Tabby {

std::string convertGLSource(GLenum source)
{
    switch (source) {
    case GL_DEBUG_SOURCE_API:
        return "API";
    case GL_DEBUG_SOURCE_WINDOW_SYSTEM:
        return "Window System";
    case GL_DEBUG_SOURCE_SHADER_COMPILER:
        return "Shader Compiler";
    case GL_DEBUG_SOURCE_THIRD_PARTY:
        return "Third Party";
    case GL_DEBUG_SOURCE_APPLICATION:
        return "Application";
    case GL_DEBUG_SOURCE_OTHER:
        return "Other";
    default:
        return "Unknown";
    }
}

std::string convertGLType(GLenum type)
{
    switch (type) {
    case GL_DEBUG_TYPE_ERROR:
        return "Error";
    case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR:
        return "Deprecated Behavior";
    case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:
        return "Undefined Behavior";
    case GL_DEBUG_TYPE_PORTABILITY:
        return "Portability";
    case GL_DEBUG_TYPE_PERFORMANCE:
        return "Performance";
    case GL_DEBUG_TYPE_MARKER:
        return "Marker";
    case GL_DEBUG_TYPE_PUSH_GROUP:
        return "Push Group";
    case GL_DEBUG_TYPE_POP_GROUP:
        return "Pop Group";
    case GL_DEBUG_TYPE_OTHER:
        return "Other";
    default:
        return "Unknown";
    }
}

void OpenGLDebugCallback(
    unsigned source,
    unsigned type,
    unsigned id,
    unsigned severity,
    int length,
    const char* message,
    const void* userParam)
{
    std::string formatted_message = fmt::format("\n(OpenGL)\n | Source: {}\n | Type: {}\n | ID: {}\n | Message: {}", convertGLSource(source), convertGLType(type), id, message);

    switch (severity) {
    case GL_DEBUG_SEVERITY_HIGH:
        TB_CORE_CRITICAL(formatted_message);
        return;
    case GL_DEBUG_SEVERITY_MEDIUM:
        TB_CORE_ERROR(formatted_message);
        return;
    case GL_DEBUG_SEVERITY_LOW:
        TB_CORE_WARN(formatted_message);
        return;
    case GL_DEBUG_SEVERITY_NOTIFICATION:
        TB_CORE_TRACE(formatted_message);
        return;
    default:
        TB_CORE_ASSERT(false);
    }
}

GLDebugUtils::GLDebugUtils()
{
#if TB_DEBUG
    std::string extensions = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
    if (extensions.find("GL_KHR_debug")) {
        m_HasDebugSupport = true;

        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(OpenGLDebugCallback, nullptr);

        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, NULL, GL_FALSE);
    }
#endif
}

GLDebugUtils::~GLDebugUtils()
{
}

void GLDebugUtils::Destroy()
{
}

void GLDebugUtils::SetObjectLabel(GLenum object_type, GLuint object_id, const std::string& name)
{
#if TB_DEBUG
    if (m_HasDebugSupport) {
        std::string altered_name;

        if (name.size() > GL_MAX_LABEL_LENGTH)
            altered_name = name.substr(0, GL_MAX_LABEL_LENGTH);
        else
            altered_name = name;

        glObjectLabel(object_type, object_id, altered_name.size(), altered_name.c_str());
    }
#endif
}
}
