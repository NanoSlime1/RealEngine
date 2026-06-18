#include "Engine.h"
#include "Core/InputSystem.h"
#include "Utils/FileSystem.h"
#include "Renderer/Core/ModelLoader.h"
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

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
    m_CubeObject.reset();
    m_Camera.reset();
    
    m_Window.Destroy();
}

bool Engine::Initialize()
{
    if (!m_Window.Create(m_WindowSettings))
    {
        return false;
    }

    glEnable(GL_DEPTH_TEST);

    InputSystem::Initialize(m_Window.GetNative());

    m_Camera = std::make_unique<Camera>(glm::vec3(0.0f, 0.0f, 5.0f));
    
    //Create Shader
    auto defaultShader = std::make_shared<Shader>(
        FileSystem::GetShaderPath("default.vert").c_str(),
        FileSystem::GetShaderPath("default.frag").c_str()
    );

    m_CubeObject = ModelLoader::LoadModel("Content/Models/Backpack/backpack.obj", defaultShader);
    
    if (!m_CubeObject)
    {
        std::cout << "[ERROR] ModelLoader returned nullptr!" << std::endl;
    }
    else
    {
        std::cout << "[SUCCESS] Model loaded and assigned to m_CubeObject!" << std::endl;
    }
    
    m_IsRunning = true;
    return true;
}

void Engine::Run()
{
    while (m_IsRunning && !m_Window.ShouldClose())
    {
        float currentFrameTime = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrameTime - m_LastFrameTime;
        m_LastFrameTime = currentFrameTime;

        ProcessInput();
        Update(deltaTime);
        Render();

        m_Window.SwapBuffers();
    }
}

void Engine::ProcessInput()
{
    InputSystem::Update();
    Window::PollEvents();
}

void Engine::Update(float deltaTime)
{
    m_Camera->Update(deltaTime);

    constexpr float rotationSpeed = 50.0f;
    m_CubeObject->transform.Rotation.y += rotationSpeed * deltaTime;

    if (m_CubeObject->transform.Rotation.y >= 360.0f)
    {
        m_CubeObject->transform.Rotation.y -= 360.0f;
    }
}

void Engine::Render()
{
    glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = m_Camera->GetViewMatrix();
    glm::mat4 projection = m_Camera->GetProjectionMatrix(m_Window.GetAspectRatio());
    
    // GameObject binds material, sets MVP and draws mesh
    m_CubeObject->Draw(view, projection);
}