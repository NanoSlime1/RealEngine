#include "Engine.h"
#include "Core/InputSystem.h"
#include "Utils/FileSystem.h"
#include "Renderer/Core/ModelLoader.h"
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

Engine::Engine(const std::string& windowTitle, int width, int height)
    : m_WindowTitle(windowTitle),
      m_Width(width),
      m_Height(height),
      m_Window(nullptr),
      m_IsRunning(false),
      m_LastFrameTime(0.0f)
{
}

Engine::~Engine()
{
    glfwTerminate();
}

bool Engine::Initialize()
{
    if (!glfwInit())
    {
        std::cout << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    m_Window = glfwCreateWindow(m_Width, m_Height, m_WindowTitle.c_str(), nullptr, nullptr);
    if (!m_Window)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(m_Window);
    glfwSetFramebufferSizeCallback(m_Window, FramebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return false;
    }

    glEnable(GL_DEPTH_TEST);

    InputSystem::Initialize(m_Window);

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
    while (m_IsRunning && !glfwWindowShouldClose(m_Window))
    {
        float currentFrameTime = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrameTime - m_LastFrameTime;
        m_LastFrameTime = currentFrameTime;

        ProcessInput();
        Update(deltaTime);
        Render();

        glfwSwapBuffers(m_Window);
    }
}

void Engine::ProcessInput()
{
    InputSystem::Update();
    glfwPollEvents();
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
    glm::mat4 projection = m_Camera->GetProjectionMatrix(static_cast<float>(m_Width) / static_cast<float>(m_Height));

    // GameObject binds material, sets MVP and draws mesh
    m_CubeObject->Draw(view, projection);
}

void Engine::FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}