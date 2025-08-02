#include "window.h"
#include "core/renderer/renderer.h"
#include "core/app/application.h"

#include <SDL3/SDL.h>

namespace Tabby {

Shared<Window> Window::Create(const WindowSpecification& spec)
{
    return CreateShared<Window>(spec);
}

Window::Window(const WindowSpecification& spec)
    : m_WindowHandle(nullptr)
    , m_Specification(spec)
{

    uint64_t flags = 0;

#ifdef TB_PLATFORM_ANDROID
    // On android, app will crash if SDL_WINDOW_FULLSCREEN is not passed.
    flags |= SDL_WINDOW_FULLSCREEN;
    flags |= SDL_WINDOW_BORDERLESS;

    m_Specification.fullscreen = true;
#endif // TB_PLATFORM_ANDROID

    switch (Application::Get()->GetSpecification().renderer_config.api) {
    case RendererConfig::API::Vulkan:
        flags |= SDL_WINDOW_VULKAN;
        break;
    case RendererConfig::API::OpenGL33:
        flags |= SDL_WINDOW_OPENGL;
        // SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        // SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef TB_PLATFORM_MACOS
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif

#if defined(TB_DEBUG)
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
#endif
        break;
    case RendererConfig::API::OpenGLES3:
        TB_CORE_ASSERT(false);
    case RendererConfig::API::Null:
        return;
    }

    m_WindowHandle = SDL_CreateWindow(
        spec.window_title.c_str(),
        spec.size.x, spec.size.y,
        flags);

    if (!m_WindowHandle) {
        TB_CORE_ERROR("(SDL) {}", SDL_GetError());
        TB_CORE_ASSERT(false);
    }

    SetResizeable(spec.resizeable);
    SetWindowSize(spec.size);
    SetMinimumSize(spec.min_size);
    SetFullscreen(spec.fullscreen);
    SetMinimize(false);
}

Window::~Window()
{
    Destroy();
}

void Window::SetResizeable(bool resizeable)
{
    SDL_SetWindowResizable((SDL_Window*)m_WindowHandle, resizeable);
}

void Window::SetWindowSize(UIntVector2 size)
{
#ifndef TB_PLATFORM_ANDROID
    if (SDL_SetWindowSize((SDL_Window*)m_WindowHandle, size.x, size.y)) {
        m_Specification.size = size;
    } else {
        TB_CORE_ERROR("(SDL) {}", SDL_GetError());
    }
#endif
}

void Window::SetMinimumSize(UIntVector2 size)
{
#ifndef TB_PLATFORM_ANDROID
    if (SDL_SetWindowMinimumSize((SDL_Window*)m_WindowHandle, size.x, size.y)) {
        m_Specification.min_size = size;
    } else {
        TB_CORE_ERROR("(SDL) {}", SDL_GetError());
    }
#endif
}

void Window::SetFullscreen(bool fullscreen)
{
#ifndef TB_PLATFORM_ANDROID
    if (SDL_SetWindowFullscreen((SDL_Window*)m_WindowHandle, fullscreen)) {
        m_Specification.fullscreen = fullscreen;
    } else {
        TB_CORE_ERROR("(SDL) {}", SDL_GetError());
    }
#endif // !TB_PLATFORM_ANDROID
}

void Window::SetMinimize(bool minimize)
{
#ifndef TB_PLATFORM_ANDROID
    if (minimize) {
        if (SDL_MinimizeWindow((SDL_Window*)m_WindowHandle)) {
            m_Specification.minimize = minimize;
        } else {
            TB_CORE_ERROR("(SDL) {}", SDL_GetError());
        }
    } else {
        if (SDL_MaximizeWindow((SDL_Window*)m_WindowHandle)) {
            m_Specification.minimize = minimize;
        } else {
            TB_CORE_ERROR("(SDL) {}", SDL_GetError());
        }
    }
#endif
}

UIntVector2 Window::GetWindowSize()
{
    return m_Specification.size;
}

UIntVector2 Window::GetWindowSizeInPixels()
{
    int x, y = 0;
    SDL_GetWindowSizeInPixels((SDL_Window*)m_WindowHandle, &x, &y);
    return { x, y };
}

uint32_t Window::GetDisplayOrientation()
{
    switch (SDL_GetCurrentDisplayOrientation(SDL_GetDisplayForWindow((SDL_Window*)m_WindowHandle))) {
    case SDL_ORIENTATION_UNKNOWN:
    case SDL_ORIENTATION_LANDSCAPE:
        return TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_LANDSCAPE;
        break;
    case SDL_DisplayOrientation::SDL_ORIENTATION_LANDSCAPE_FLIPPED:
        return TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_LANDSCAPE_FLIPPED;
        break;
    case SDL_DisplayOrientation::SDL_ORIENTATION_PORTRAIT:
        return TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_PORTRAIT;
        break;
    case SDL_DisplayOrientation::SDL_ORIENTATION_PORTRAIT_FLIPPED:
        return TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_PORTRAIT_FLIPPED;
        break;
    }
}

void Window::Destroy()
{
    if (m_WindowHandle) {
        SDL_DestroyWindow((SDL_Window*)m_WindowHandle);
        m_WindowHandle = nullptr;
    }
}

}
