#define GLAD_GL_IMPLEMENTATION
#include "gl_common.h"

#include "gl_graphics_context.h"
#include "gl_debug_util.h"

#include "core/app/application.h"

#include <tracy/TracyOpenGL.hpp>

namespace Tabby {

GLGraphicsContext::GLGraphicsContext(const RendererConfig& config)
{

    auto main_window = Application::Get()->GetWindowManager()->GetWindow("main");
    TB_CORE_ASSERT_TAGGED(!s_Instance, "Graphics context is already initialized.");

    s_Instance = this;

    SDL_GLContext window_context = SDL_GL_CreateContext((SDL_Window*)main_window->GetSDLWindow());
    SDL_GL_MakeCurrent((SDL_Window*)main_window->GetSDLWindow(), window_context);

    int status = gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress);
    TB_CORE_ASSERT_TAGGED(status, "Failed to initialize Glad.");

    TracyGpuContext;

    std::string version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    size_t dotPosition = version.find('.');

    int major = std::stoi(version.substr(0, dotPosition));
    int minor = std::stoi(version.substr(dotPosition + 1));

    TB_CORE_ASSERT_TAGGED(major > 3 || (major == 3 && minor >= 3), "Tabby requires at least OpenGL version 3.3.");

    m_DebugUtils = CreateShared<GLDebugUtils>();
}

GLGraphicsContext::~GLGraphicsContext() { Destroy(); }

void GLGraphicsContext::Destroy()
{
    m_DebugUtils->Destroy();
}

}
