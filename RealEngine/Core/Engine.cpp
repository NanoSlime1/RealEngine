#include <glad/glad.h>
#include "Engine.h"
#include "Core/InputSystem.h"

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

    m_IsRunning = true;
    return true;
}

void Engine::Run()
{
    if (m_Game)
    {
        m_Game->OnStart();
    }
    m_LastFrameTime = glfwGetTime();

    while (m_IsRunning && !m_Window.ShouldClose())
    {
        double currentFrameTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentFrameTime - m_LastFrameTime);
        deltaTime = std::min(deltaTime, 0.1f);
        
        m_LastFrameTime = currentFrameTime;

        ProcessInput();
        m_Editor.BeginFrame();

        bool useEditorCamera = IsEditorCameraActive();
        m_Editor.Update(deltaTime, useEditorCamera);
        if (m_Game)
        {
            m_Game->OnUpdate(deltaTime);
        }
        m_SceneRoot->Update(deltaTime);

        m_Editor.Draw(m_SceneRoot, m_EntityManager, m_Sun, m_PointLight, m_Renderer->GetSettings());

        const Camera& camera = useEditorCamera ? m_Editor.GetCamera() : *m_GameCamera;
        m_Renderer->Render(camera, m_Window, *m_SceneRoot, m_EntityManager, m_Sun, m_PointLight);
        m_Editor.EndFrame();

        m_Window.SwapBuffers();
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
