#include "../renderer/ui/imgui_renderer.h"
#include "../filesystem/filesystem.h"
#include "event/event_application.h"
#include "window/window_manager.h"
#include "../renderer/renderer.h"
#include "asset/asset_manager.h"
#include "../foundation/time.h"
#include "application.h"
#include "input/input.h"

namespace Tabby {

Application::Application(const ApplicationSpecification& spec)
    : m_Specification(spec)
{
    TB_CORE_ASSERT_TAGGED(!s_Instance, "Application already exists.");
    s_Instance = this;
    m_Running = true;

    std::string app_name;
    std::unordered_set<char> char_filter = {
        'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l',
        'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x',
        'y', 'z', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
        '_', '-'
    };

    for (int i = 0; i < m_Specification.developer.size(); i++) {
        bool valid = char_filter.find(m_Specification.developer[i]) != char_filter.end();
        TB_CORE_ASSERT_TAGGED(valid, "Developer name contains illegal character. Only these characters can be used. \"abcdefghijklmnopqrstuvwxyz1234567890_-\"");
    }

    for (int i = 0; i < m_Specification.name.size(); i++) {
        bool valid = char_filter.find(m_Specification.name[i]) != char_filter.end();
        TB_CORE_ASSERT_TAGGED(valid, "Application name contains illegal character. Only these characters can be used. \"abcdefghijklmnopqrstuvwxyz1234567890_-\"");
    }

    FileSystem::Init({ m_Specification.working_directory });

    m_WindowManger = WindowManager::Init();
    m_Specification.main_window_spec.event_callback = TB_BIND_EVENT_FUNCTION(Application::OnEvent);
    m_WindowManger->AddWindow("main", m_Specification.main_window_spec);

    auto main_window = m_WindowManger->GetWindow("main");

    Input::Init();
    AssetManager::Init();
    Renderer::Init(spec.renderer_config);

    m_RootSystem = spec.root_system;
    m_RootSystem->Launch();

    uint64_t application_flags = Application::Get()->GetFlags();
    if ((application_flags & TABBY_LAUNCH_OPTION_IMGUI) && spec.renderer_config.api != RendererConfig::API::Null && !spec.renderer_config.headless) {
        m_ImGuiRenderer = ImGuiRenderer::Create();
        m_ImGuiRenderer->Launch(main_window->GetSDLWindow());
    }

    TB_CORE_TRACE("Application specifications");
    TB_CORE_TRACE("\tWorking directory: {}", m_Specification.working_directory);
    TB_CORE_TRACE("\tFlags: {}", m_Specification.flags);
    TB_CORE_TRACE("\tImgui enabled: {}", (bool)(m_Specification.flags & TABBY_LAUNCH_OPTION_IMGUI));

    TB_CORE_TRACE("Main window specifications");
    TB_CORE_TRACE("\tName: {}", m_Specification.main_window_spec.window_title);
    TB_CORE_TRACE("\tExtent: {}, {}", m_Specification.main_window_spec.size.x, m_Specification.main_window_spec.size.y);
    TB_CORE_TRACE("\tMinimum extent: {}, {}", m_Specification.main_window_spec.min_size.x, m_Specification.main_window_spec.min_size.y);
    TB_CORE_TRACE("\tFullscreen mode: {}", (bool)(m_Specification.main_window_spec.fullscreen));
    TB_CORE_TRACE("\tResizeable: {}", (bool)(m_Specification.main_window_spec.resizeable));
}

void Application::Destroy()
{
    Renderer::WaitDevice();
    m_RootSystem->Destroy();
    delete m_RootSystem;

    if (m_ImGuiRenderer) {
        m_ImGuiRenderer->Destroy();
        delete m_ImGuiRenderer;
    }

    Input::Shutdown();
    AssetManager::Shutdown();
    FileSystem::Shutdown();
    Renderer::Shutdown();
    WindowManager::Shutdown();
}

ApplicationResult Application::Run()
{
    if (!m_Running)
        return TABBY_APPLICATION_SUCCESS;

    Time::FrameStart();

    {
        if (Renderer::BeginFrame()) {

            if (m_ImGuiRenderer) {
                m_ImGuiRenderer->BeginFrame();
            }

            m_RootSystem->OnUpdate();

            if (m_ImGuiRenderer) {
                m_ImGuiRenderer->EndFrame();
            }

            Renderer::EndFrame();
        }
    }
    Input::Update();

    return TABBY_APPLICATION_CONTINUE;
}

void Application::OnEvent(Event& e)
{
    EventDispatcher dispatcher(e);
    dispatcher.Dispatch<AppCloseEvent>(TB_BIND_EVENT_FUNCTION(Application::OnExit));
    dispatcher.Dispatch<WindowResizeEvent>(TB_BIND_EVENT_FUNCTION(Application::OnMainWindowResize));

    m_RootSystem->OnEvent(e);
}

bool Application::OnExit(AppCloseEvent& e)
{
    m_Running = false;
    return true;
}

bool Application::OnMainWindowResize(WindowResizeEvent& e)
{

    return true;
}

}
