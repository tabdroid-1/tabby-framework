#include "../application.h"
#include "input.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_mouse.h>

namespace Tabby {

void Input::Init()
{
    if (!s_Instance)
        s_Instance = new Input();
}
void Input::Shutdown()
{
    if (s_Instance)
        delete s_Instance;
}

void Input::Update()
{
    for (auto& data : s_Instance->m_WindowInputData) {
        data.second.motion = { 0.0f, 0.0f };
        data.second.wheel = { 0.0f, 0.0f };
        data.second.previous_key_states = data.second.current_key_states;
        data.second.previous_mouse_button_states = data.second.current_mouse_button_states;
    }
}

void Input::OnEvent(void* event)
{

    auto sdl_event = (SDL_Event*)event;

    switch (sdl_event->type) {

    case SDL_EVENT_KEY_DOWN: {

        Shared<Window> window = Application::Get()->GetWindowManager()->GetWindow(sdl_event->key.windowID);
        if (!window)
            break;

        SDL_PropertiesID prop_id = SDL_GetWindowProperties((SDL_Window*)window->GetSDLWindow());
        const char* window_tag = SDL_GetStringProperty(prop_id, "tabby_window_tag", "NO TAG FOUND");

        auto& inputData = s_Instance->m_WindowInputData[window_tag];

        inputData.current_key_states[(KeyCode)sdl_event->key.scancode] = true;

        break;
    }
    case SDL_EVENT_KEY_UP: {
        Shared<Window> window = Application::Get()->GetWindowManager()->GetWindow(sdl_event->key.windowID);
        if (!window)
            break;

        SDL_PropertiesID prop_id = SDL_GetWindowProperties((SDL_Window*)window->GetSDLWindow());
        const char* window_tag = SDL_GetStringProperty(prop_id, "tabby_window_tag", "NO TAG FOUND");

        auto& inputData = s_Instance->m_WindowInputData[window_tag];
        inputData.current_key_states[(KeyCode)sdl_event->key.scancode] = false;
        break;
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
        Shared<Window> window = Application::Get()->GetWindowManager()->GetWindow(sdl_event->button.windowID);
        if (!window)
            break;

        SDL_PropertiesID prop_id = SDL_GetWindowProperties((SDL_Window*)window->GetSDLWindow());
        const char* window_tag = SDL_GetStringProperty(prop_id, "tabby_window_tag", "NO TAG FOUND");

        auto& inputData = s_Instance->m_WindowInputData[window_tag];
        inputData.current_mouse_button_states[(MouseCode)sdl_event->button.down] = true;
        break;
    }
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        Shared<Window> window = Application::Get()->GetWindowManager()->GetWindow(sdl_event->button.windowID);
        if (!window)
            break;

        SDL_PropertiesID prop_id = SDL_GetWindowProperties((SDL_Window*)window->GetSDLWindow());
        const char* window_tag = SDL_GetStringProperty(prop_id, "tabby_window_tag", "NO TAG FOUND");

        auto& inputData = s_Instance->m_WindowInputData[window_tag];
        inputData.current_mouse_button_states[(MouseCode)sdl_event->button.button] = false;
        break;
    }
    case SDL_EVENT_MOUSE_MOTION: {

        Shared<Window> window = Application::Get()->GetWindowManager()->GetWindow(sdl_event->motion.windowID);
        if (!window)
            break;

        SDL_PropertiesID prop_id = SDL_GetWindowProperties((SDL_Window*)window->GetSDLWindow());
        const char* window_tag = SDL_GetStringProperty(prop_id, "tabby_window_tag", "NO TAG FOUND");

        auto& inputData = s_Instance->m_WindowInputData[window_tag];
        inputData.position = { sdl_event->motion.x, sdl_event->motion.y };
        inputData.motion = { sdl_event->motion.xrel, sdl_event->motion.yrel };

        break;
    }
    case SDL_EVENT_MOUSE_WHEEL: {

        Shared<Window> window = Application::Get()->GetWindowManager()->GetWindow(sdl_event->wheel.windowID);
        if (!window)
            break;

        SDL_PropertiesID prop_id = SDL_GetWindowProperties((SDL_Window*)window->GetSDLWindow());
        const char* window_tag = SDL_GetStringProperty(prop_id, "tabby_window_tag", "NO TAG FOUND");

        auto& inputData = s_Instance->m_WindowInputData[window_tag];
        inputData.wheel = { sdl_event->wheel.x, sdl_event->wheel.y };
        break;
    }
    }
}

bool Input::GetKeyDown(KeyCode key, const std::string& window_tag)
{
    return s_Instance->m_WindowInputData[window_tag].current_key_states[key] && !s_Instance->m_WindowInputData[window_tag].previous_key_states[key];
}

bool Input::GetKeyUp(KeyCode key, const std::string& window_tag)
{
    return !s_Instance->m_WindowInputData[window_tag].current_key_states[key] && s_Instance->m_WindowInputData[window_tag].previous_key_states[key];
}

bool Input::GetKey(KeyCode key, const std::string& window_tag)
{
    return s_Instance->m_WindowInputData[window_tag].current_key_states[key];
}

bool Input::GetMouseButtonDown(MouseCode button, const std::string& window_tag)
{
    return s_Instance->m_WindowInputData[window_tag].current_mouse_button_states[button] && !s_Instance->m_WindowInputData[window_tag].previous_mouse_button_states[button];
}

bool Input::GetMouseButtonUp(MouseCode button, const std::string& window_tag)
{
    return !s_Instance->m_WindowInputData[window_tag].current_mouse_button_states[button] && s_Instance->m_WindowInputData[window_tag].previous_mouse_button_states[button];
}

bool Input::GetMouseButton(MouseCode button, const std::string& window_tag)
{
    return s_Instance->m_WindowInputData[window_tag].current_mouse_button_states[button];
}

Vector2 Input::GetMouseScrollDelta(const std::string& window_tag)
{
    return s_Instance->m_WindowInputData[window_tag].wheel;
}

Vector2 Input::GetMouseMotion(const std::string& window_tag)
{
    return s_Instance->m_WindowInputData[window_tag].motion;
}

float Input::GetMouseMotionX(const std::string& window_tag)
{
    return GetMouseMotion(window_tag).x;
}

float Input::GetMouseMotionY(const std::string& window_tag)
{
    return GetMouseMotion(window_tag).y;
}

Vector2 Input::GetMousePosition(const std::string& window_tag)
{
    return s_Instance->m_WindowInputData[window_tag].position;
}

float Input::GetMousePositionX(const std::string& window_tag)
{
    return GetMousePosition(window_tag).x;
}

float Input::GetMousePositionY(const std::string& window_tag)
{
    return GetMousePosition(window_tag).y;
}

void Input::LockCursor(bool enabled, const std::string& window_tag)
{

    Shared<Window> window = Application::Get()->GetWindowManager()->GetWindow(window_tag);
    SDL_SetWindowRelativeMouseMode((SDL_Window*)window->GetSDLWindow(), enabled);
}

}
