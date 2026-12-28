#include <glad/glad.h>
#include "Engine.h"

#include "Core/InputSystem.h"
#include "Core/Profiler.h"
#include "Scene/SceneFile.h"

Engine::Engine(const WindowSettings& windowSettings)
    : m_WindowSettings(windowSettings),
      m_IsRunning(false),
      m_LastFrameTime(0.0f)
{
}

Engine::~Engine()
{
    Shutdown();
}

void Engine::Shutdown()
{
    m_GameCamera = nullptr;
    m_Game.reset();

    m_SceneRoot.reset();
    m_Renderer.reset();

    m_Editor.Shutdown();

    m_Window.Destroy();
}

bool Engine::Initialize()
{
    if (!m_Window.Create(m_WindowSettings))
    {
        return false;
    }

    InputSystem::Initialize(m_Window.GetNative());
    m_Editor.Initialize(m_Window.GetNative());

    m_Renderer = std::make_unique<Renderer>();
    m_SceneRoot = std::make_shared<GameObject>("Scene");

    auto lamp = std::make_shared<GameObject>("Point Light");
    lamp->SetLight(std::make_shared<PointLight>());
    lamp->transform.Position = lamp->GetLight()->Position;
    m_SceneRoot->AddChild(lamp);

    m_IsRunning = true;
    return true;
}

void Engine::Run()
{
    if (m_Game)
    {
        m_Game->OnStart();
    }
    
    LoadScene(SceneFilePath, *m_SceneRoot, m_Sun, m_Renderer->GetDefaultShader());
    m_LastFrameTime = glfwGetTime();

    while (m_IsRunning && !m_Window.ShouldClose())
    {
        double currentFrameTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentFrameTime - m_LastFrameTime);
        deltaTime = std::min(deltaTime, 0.1f);
        
        m_LastFrameTime = currentFrameTime;

        Profiler::BeginFrame();
        {
            PROFILE_SCOPE("Input");
            ProcessInput();
        }
        m_Editor.BeginFrame();

        bool useEditorCamera = IsEditorActive();
        m_Editor.Update(deltaTime, useEditorCamera);
        
        // The game stands still until Play is pressed
        if (m_Editor.IsPlaying())
        {
            if (m_Game)
            {
                PROFILE_SCOPE("Game Update");
                m_Game->OnUpdate(deltaTime);
            }
            {
                PROFILE_SCOPE("Scene Update");
                m_SceneRoot->Update(deltaTime);
            }
        }
        {
            PROFILE_SCOPE("Editor UI");
            // In game mode the click belongs to the game
            if (IsEditorActive())
            {
                m_Editor.PickObject(m_SceneRoot, GetActiveCamera());
                m_Editor.DrawGizmo(m_SceneRoot, GetActiveCamera());
            }
            m_Editor.Draw(m_SceneRoot, m_EntityManager, m_Sun, m_Renderer->GetSettings(),
                          m_Renderer->GetDefaultShader());
        }
        
        // Checked after Draw, so both F5 and the button are caught
        if (m_Game && m_WasPlaying && !m_Editor.IsPlaying())
        {
            m_Game->OnStop();
        }
        m_WasPlaying = m_Editor.IsPlaying();
        
        // The setting lives with the other render settings, but the window owns the swap
        bool wantsVSync = m_Renderer->GetSettings().VSync;
        if (wantsVSync != m_Window.IsVSync())
        {
            m_Window.SetVSync(wantsVSync);
        }

        {
            PROFILE_SCOPE("Render");
            const Camera& camera = GetActiveCamera();
            m_Renderer->GetSettings().ShowLightMarkers = IsEditorActive();
            m_Renderer->SetSelectedObject(IsEditorActive() ? m_Editor.GetSelected().get() : nullptr);
            
            m_Renderer->Render(camera, m_Window, *m_SceneRoot, m_EntityManager, m_Sun);
        }
        {
            PROFILE_SCOPE("ImGui Render");
            m_Editor.EndFrame();
        }
        {
            PROFILE_SCOPE("Swap Buffers");
            m_Window.SwapBuffers();
        }
        Profiler::EndFrame();
    }
}

void Engine::SetGame(std::unique_ptr<Game> game)
{
    m_Game = std::move(game);
    if (m_Game)
    {
        m_Game->m_Engine = this;
    }
}

void Engine::ProcessInput()
{
    InputSystem::Update();
    Window::PollEvents();
}
