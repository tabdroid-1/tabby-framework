#include "../event/event_application.h"
#include "../event/event_mouse.h"
#include "../event/event_key.h"
#include "window_manager.h"
#include "../application.h"
#include "../input/input.h"

#include <SDL3/SDL.h>
#include "backends/imgui_impl_sdl3.cpp"

namespace Tabby {

WindowManager::WindowManager()
{

    uint64_t application_flags = Application::Get()->GetFlags();

#ifdef TB_PLATFORM_LINUX
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "wayland,x11");

    if (application_flags & TABBY_LAUNCH_OPTION_X11)
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11");
#endif

    {
        std::ostringstream oss {};
        bool first = true;

        if (application_flags & TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_LANDSCAPE) {
            if (!first)
                oss << " ";
            oss << "LandscapeLeft";
            first = false;
        }

        if (application_flags & TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_LANDSCAPE_FLIPPED) {
            if (!first)
                oss << " ";
            oss << "LandscapeRight";
            first = false;
        }

        if (application_flags & TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_PORTRAIT) {
            if (!first)
                oss << " ";
            oss << "Portrait";
            first = false;
        }

        if (application_flags & TABBY_LAUNCH_OPTION_SCREEN_ORIENTATION_PORTRAIT_FLIPPED) {
            if (!first)
                oss << " ";
            oss << "PortraitUpsideDown";
            first = false;
        }

        if (!oss.str().empty())
            SDL_SetHint(SDL_HINT_ORIENTATIONS, oss.str().c_str());
    }

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK)) {
        TB_CORE_INFO("{}", SDL_GetError());
        TB_CORE_ASSERT_TAGGED(false, "Could not initialize SDL!");
    }

#ifdef TB_PLATFORM_LINUX
    TB_CORE_TRACE("Running on {}", SDL_GetCurrentVideoDriver());
#endif
}

WindowManager::~WindowManager()
{
}

WindowManager* WindowManager::Init()
{
    if (!s_Instance)
        s_Instance = new WindowManager();

    return s_Instance;
}

void WindowManager::Shutdown()
{
    if (s_Instance)
        delete s_Instance;
}

void WindowManager::AddWindow(const std::string tag, const WindowSpecification& spec)
{
    if (s_Instance->m_ActiveWindowsByTag.find(tag) != s_Instance->m_ActiveWindowsByTag.end()) {
        TB_CORE_ERROR("A window with tag \'{}\' already exists", tag);
        return;
    }

    auto window = Window::Create(spec);
    auto window_id = SDL_GetWindowID((SDL_Window*)window->GetSDLWindow());
    s_Instance->m_ActiveWindowsByTag[tag] = window;
    s_Instance->m_ActiveWindowsByID[window_id] = window;

    SDL_PropertiesID prop_id = SDL_GetWindowProperties((SDL_Window*)window->GetSDLWindow());
    SDL_SetStringProperty(prop_id, "tabby_window_tag", tag.c_str());
}

void WindowManager::RemoveWindow(const std::string& tag)
{
    auto it_tag = s_Instance->m_ActiveWindowsByTag.find(tag);
    if (it_tag == s_Instance->m_ActiveWindowsByTag.end()) {
        TB_CORE_ERROR("A window with tag \'{}\' does not exist", tag);
        return;
    }

    auto window_id = SDL_GetWindowID((SDL_Window*)it_tag->second->GetSDLWindow());

    auto it_id = s_Instance->m_ActiveWindowsByID.find(window_id);
    if (it_id == s_Instance->m_ActiveWindowsByID.end()) {
        TB_CORE_ERROR("A window with id \'{}\' does not exist", (uint64_t)window_id);
        return;
    }

    it_tag->second->Destroy();

    s_Instance->m_ActiveWindowsByTag.erase(it_tag);
    s_Instance->m_ActiveWindowsByID.erase(it_id);
}

Shared<Window> WindowManager::GetWindow(const std::string& tag)
{
    auto it = s_Instance->m_ActiveWindowsByTag.find(tag);
    if (it == s_Instance->m_ActiveWindowsByTag.end()) {
        TB_CORE_ERROR("A window with tag \'{}\' does not exist", tag);
        return nullptr;
    }

    return it->second;
}

Shared<Window> WindowManager::GetWindow(uint32_t id)
{
    auto it = s_Instance->m_ActiveWindowsByID.find(id);
    if (it == s_Instance->m_ActiveWindowsByID.end()) {
        // Annoying...
        // TB_CORE_ERROR("A window with id \'{}\' does not exist", id);
        return nullptr;
    }

    return it->second;
}

const std::unordered_map<std::string, Shared<Window>>& WindowManager::GetAllWindowsByTag()
{
    return m_ActiveWindowsByTag;
}

const std::unordered_map<uint64_t, Shared<Window>>& WindowManager::GetAllWindowsByID()
{
    return m_ActiveWindowsByID;
}

uint32_t WindowManager::GetDisplayOrientation(uint32_t display_id)
{

    switch (SDL_GetCurrentDisplayOrientation(display_id)) {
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

ApplicationResult WindowManager::ProcessEvents(void* event)
{

    auto sdl_event = (SDL_Event*)event;
    auto window_manager = Application::Get()->GetWindowManager();

    uint64_t flags = Application::Get()->GetFlags();

    if ((flags & TABBY_LAUNCH_OPTION_IMGUI) && Renderer::GetConfig().api != RendererConfig::API::Null && !Renderer::GetConfig().headless)
        ImGui_ImplSDL3_ProcessEvent((SDL_Event*)event);

    Input::OnEvent(event);

    switch (sdl_event->type) {

    case SDL_EVENT_DISPLAY_ORIENTATION:
    case SDL_EVENT_WINDOW_RESIZED:
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: {
        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->window.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->window.windowID];

        window->m_Specification.size = { sdl_event->window.data1, sdl_event->window.data2 };

        WindowResizeEvent resizeEvent(window->m_Specification.size.x, window->m_Specification.size.y, window->GetWindowSizeInPixels().x, window->GetWindowSizeInPixels().y);

        if (window->m_Specification.event_callback)
            window->m_Specification.event_callback(resizeEvent);

        break;
    }

    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->window.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->window.windowID];

        WindowCloseEvent closeEvent;
        window->m_Specification.event_callback(closeEvent);

        SDL_PropertiesID prop_id = SDL_GetWindowProperties((SDL_Window*)window->GetSDLWindow());
        const char* window_tag = SDL_GetStringProperty(prop_id, "tabby_window_tag", "NO TAG FOUND");
        Application::Get()->GetWindowManager()->RemoveWindow(window_tag);

        break;
    }

    case SDL_EVENT_KEY_DOWN: {
        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->key.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->key.windowID];

        if (sdl_event->key.repeat == 0) {
            KeyPressedEvent keyPressedEvent((KeyCode)sdl_event->key.scancode, false);
            window->m_Specification.event_callback(keyPressedEvent);
        }
        break;
    }

    case SDL_EVENT_KEY_UP: {
        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->key.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->key.windowID];

        KeyReleasedEvent keyReleasedEvent((KeyCode)sdl_event->key.scancode);
        window->m_Specification.event_callback(keyReleasedEvent);
        break;
    }

    case SDL_EVENT_TEXT_INPUT: {
        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->text.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->text.windowID];

        KeyTypedEvent keyTypedEvent((KeyCode)sdl_event->text.text[0]);
        window->m_Specification.event_callback(keyTypedEvent);
        break;
    }

    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->button.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->button.windowID];

        if (sdl_event->button.down) {
            MouseButtonPressedEvent mouseButtonPressedEvent((MouseCode)sdl_event->button.button);
            window->m_Specification.event_callback(mouseButtonPressedEvent);
        }
        break;
    }

    case SDL_EVENT_MOUSE_BUTTON_UP: {
        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->button.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->button.windowID];

        if (sdl_event->button.down) {
            MouseButtonReleasedEvent mouseButtonReleasedEvent((MouseCode)sdl_event->button.button);
            window->m_Specification.event_callback(mouseButtonReleasedEvent);
        }
        break;
    }

    case SDL_EVENT_MOUSE_MOTION: {

        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->motion.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->motion.windowID];

        SDL_Window* window_sdl = (SDL_Window*)window->GetSDLWindow();

        MouseMovedEvent mouseMovedEvent(static_cast<float>(sdl_event->motion.x), static_cast<float>(sdl_event->motion.y));
        window->m_Specification.event_callback(mouseMovedEvent);
        break;
    }

    case SDL_EVENT_MOUSE_WHEEL: {
        if (s_Instance->m_ActiveWindowsByID.find(sdl_event->wheel.windowID) == s_Instance->m_ActiveWindowsByID.end())
            break;

        auto& window = window_manager->m_ActiveWindowsByID[sdl_event->wheel.windowID];

        MouseScrolledEvent mouseScrolledEvent(static_cast<float>(sdl_event->wheel.x), static_cast<float>(sdl_event->wheel.y));
        window->m_Specification.event_callback(mouseScrolledEvent);
        break;
    }

    case SDL_EVENT_QUIT: {
        AppCloseEvent close_event;
        Application::Get()->OnEvent(close_event);

        return TABBY_APPLICATION_SUCCESS;
    }
    }
    return TABBY_APPLICATION_CONTINUE;
}

}
