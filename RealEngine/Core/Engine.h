#pragma once

#include <string>
#include <memory>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Core/Camera.h"
#include "Core/Window.h"
#include "Scene/GameObject.h"
#include "Renderer/Core/Texture.h"
#include "Renderer/Shaders/Shader.h"

class Engine
{
public:
    explicit Engine(const WindowSettings& windowSettings = {});
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    bool Initialize();
    void Run();

private:
    void ProcessInput();
    void Update(float deltaTime);
    void Render();
    
    void Shutdown();

private:
    WindowSettings m_WindowSettings;
    Window m_Window;
    bool m_IsRunning;

    float m_LastFrameTime;
    
    std::unique_ptr<Camera> m_Camera;
    std::shared_ptr<GameObject> m_CubeObject;
};