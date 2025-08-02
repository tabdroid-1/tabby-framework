#pragma once

#include "core/foundation/types.h"
#include "../event/event.h"

namespace Tabby {

struct WindowSpecification {
    using EventCallbackFn = std::function<void(Event&)>;

    std::string window_title; // window title
    UIntVector2 size;
    UIntVector2 min_size;
    bool fullscreen;
    bool resizeable = true;
    bool minimize = false;
    EventCallbackFn event_callback;

    static WindowSpecification Default()
    {
        WindowSpecification spec;
        spec.window_title = "Window";
        spec.size = { 1920, 1080 };
        spec.min_size = { 192, 108 };
        spec.fullscreen = false;
        spec.resizeable = true;
        return spec;
    }
};

class Window {
public:
    static Shared<Window> Create(const WindowSpecification& spec);

    Window(const WindowSpecification& spec);
    ~Window();

    void SetResizeable(bool resizeable);
    void SetWindowSize(UIntVector2 size);
    void SetMinimumSize(UIntVector2 size);
    void SetFullscreen(bool fullscreen);
    void SetMinimize(bool maximize);

    bool IsResizeable() { return m_Specification.resizeable; }
    bool IsFullscreen() { return m_Specification.fullscreen; }
    bool IsMinimized() { return m_Specification.minimize; }
    UIntVector2 GetWindowSize();
    UIntVector2 GetWindowSizeInPixels();
    UIntVector2 GetMinimumSize() { return m_Specification.min_size; }

    uint32_t GetDisplayOrientation();

    const WindowSpecification& GetSpecification() const { return m_Specification; }
    void* GetSDLWindow() const { return m_WindowHandle; }

    void Destroy();

private:
    void* m_WindowHandle;

    WindowSpecification m_Specification;

    friend class WindowManager;
};
}
