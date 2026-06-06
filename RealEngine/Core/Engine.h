#pragma once

#include <string>
#include <memory>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Core/Camera.h"
#include "Scene/GameObject.h"
#include "Renderer/Core/Texture.h"
#include "Renderer/Shaders/Shader.h"

class Engine
{
public:
    Engine(const std::string& windowTitle = "Real Engine 3D", int width = 1280, int height = 720);
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    bool Initialize();
    void Run();

private:
    void ProcessInput();
    void Update(float deltaTime);
    void Render();

    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);

private:
    std::string m_WindowTitle;
    int m_Width;
    int m_Height;

    GLFWwindow* m_Window;
    bool m_IsRunning;

    float m_LastFrameTime;
    
    std::unique_ptr<Camera> m_Camera;
    std::shared_ptr<GameObject> m_CubeObject;
};