#pragma once

#include <memory>
#include "Core/Audio.h"
#include "Core/Game.h"
#include "Core/Window.h"
#include "ECS/EntityManager.h"
#include "Editor/Editor.h"
#include "Renderer/Renderer.h"
#include "Scene/GameObject.h"
#include "Scene/DirectionalLight.h"
#include "Scene/PointLight.h"

class Engine
{
public:
    explicit Engine(const WindowSettings& windowSettings = {});
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    bool Initialize();
    void Run();

    void SetGame(std::unique_ptr<Game> game);

    ECS::EntityManager& GetEntityManager() { return m_EntityManager; }
    Renderer& GetRenderer() { return *m_Renderer; }
    const Window& GetWindow() const { return m_Window; }
    Audio& GetAudio() { return m_Audio; }
    Editor& GetEditor() { return m_Editor; }
    GameObject& GetSceneRoot() { return *m_SceneRoot; }
    
    void SetGameCamera(Camera* camera) { m_GameCamera = camera; }
    
    // No game camera means the editor camera is used
    // Ends the main loop after this frame
    void Quit() { m_IsRunning = false; }

    bool IsEditorActive() const { return !m_GameCamera || !m_Editor.IsPlaying() || m_Editor.IsUsingEditorCamera(); }
    // The camera the frame is rendered with
    Camera& GetActiveCamera() { return IsEditorActive() ? m_Editor.GetCamera() : *m_GameCamera; }

private:
    void ProcessInput();
    void Shutdown();
    
    WindowSettings m_WindowSettings;
    Window m_Window;
    Audio m_Audio;
    Editor m_Editor;
    bool m_IsRunning;
    bool m_WasPlaying = false;

    double m_LastFrameTime;

    std::unique_ptr<Renderer> m_Renderer;
    std::shared_ptr<GameObject> m_SceneRoot;

    DirectionalLight m_Sun;
    PointLight m_PointLight;

    ECS::EntityManager m_EntityManager;

    std::unique_ptr<Game> m_Game;
    Camera* m_GameCamera = nullptr;
};
