#pragma once

#include "event/event_application.h"
#include "window/window_manager.h"
#include "../foundation/subsystem.h"
#include "../foundation/defines.h"
#include "../renderer/renderer.h"
#include "window/window.h"

namespace Tabby {

class ImGuiRenderer;

struct ApplicationCommandLineArgs {
    int count = 0;
    char** args = nullptr;

    const char* operator[](int index) const
    {
        TB_CORE_ASSERT(index < count);
        return args[index];
    }
};

struct ApplicationSpecification {
    std::string developer = "example";
    std::string name = "example_app";
    ApplicationCommandLineArgs args;
    WindowSpecification main_window_spec;
    RendererConfig renderer_config;
    std::string working_directory;
    Subsystem* root_system;
    uint64_t flags = 0;
};

// need to be defined by user
extern ApplicationSpecification ConstructRootSystem(ApplicationCommandLineArgs args);

class Application {
public:
    Application(const ApplicationSpecification& spec);

    static Application* Get() { return s_Instance; }

    ApplicationResult Run();
    void Destroy();
    void OnEvent(Event& e);

    WindowManager* GetWindowManager() const { return m_WindowManger; }

    uint64_t GetFlags() const { return m_Specification.flags; }
    void SetFlags(uint64_t flags);
    const ApplicationSpecification& GetSpecification() { return m_Specification; }

private:
    bool OnExit(AppCloseEvent& e);
    bool OnMainWindowResize(WindowResizeEvent& e);

private:
    inline static Application* s_Instance;

    ApplicationSpecification m_Specification;
    ImGuiRenderer* m_ImGuiRenderer;
    WindowManager* m_WindowManger;
    Subsystem* m_RootSystem;
    bool m_Running;
};

}
