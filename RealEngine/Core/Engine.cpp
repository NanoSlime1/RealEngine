#include "Engine.h"
#include "Core/InputSystem.h"
#include "Utils/FileSystem.h"
#include "Renderer/Core/ModelLoader.h"
#include "Renderer/Core/Primitives.h"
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
    m_DefaultShader.reset();
    m_GizmoShader.reset();
    m_SphereMesh.reset();
    m_ImGuiLayer.Shutdown();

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
    m_ImGuiLayer.Initialize(m_Window.GetNative());

    m_Camera = std::make_unique<Camera>(glm::vec3(0.0f, 0.0f, 5.0f));
    
    //Create Shader
    m_DefaultShader = std::make_shared<Shader>(
        FileSystem::GetShaderPath("default.vert").c_str(),
        FileSystem::GetShaderPath("default.frag").c_str()
    );

    m_GizmoShader = std::make_shared<Shader>(
        FileSystem::GetShaderPath("gizmo.vert").c_str(),
        FileSystem::GetShaderPath("gizmo.frag").c_str()
    );
    m_SphereMesh = Primitives::CreateSphere();

    m_CubeObject = ModelLoader::LoadModel("Content/Models/Backpack/backpack.obj", m_DefaultShader);
    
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
        m_ImGuiLayer.BeginFrame();

        Update(deltaTime);
        m_DebugPanel.Draw(m_Sun, m_PointLight);
        m_HierarchyPanel.Draw(m_CubeObject);
        m_InspectorPanel.Draw(m_HierarchyPanel.GetSelected().get());

        Render();
        m_ImGuiLayer.EndFrame();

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
    // Like the UE viewport: hold the right mouse button to fly the camera.
    // Don't start it while the mouse is over an ImGui window, but don't stop it there either.
    bool wantsCameraControl = InputSystem::IsMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT)
        && (m_IsCameraControlled || !m_ImGuiLayer.WantsMouse());

    if (wantsCameraControl != m_IsCameraControlled)
    {
        m_IsCameraControlled = wantsCameraControl;
        InputSystem::SetCursorCaptured(m_IsCameraControlled);
    }

    if (m_IsCameraControlled)
    {
        m_Camera->Update(deltaTime);
    }
}

void Engine::Render()
{
    glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = m_Camera->GetViewMatrix();
    glm::mat4 projection = m_Camera->GetProjectionMatrix(m_Window.GetAspectRatio());

    // Same for every object, so set once per frame instead of per draw
    m_DefaultShader->Use();
    
    // A zero vector from the UI can't be normalized
    glm::vec3 lightDirection = glm::length(m_Sun.Direction) > 0.0001f
        ? glm::normalize(m_Sun.Direction)
        : glm::vec3(0.0f, -1.0f, 0.0f);
    m_DefaultShader->SetVec3("u_LightDirection", lightDirection);
    m_DefaultShader->SetVec3("u_LightColor", m_Sun.Color * m_Sun.Intensity);

    m_DefaultShader->SetVec3("u_PointLightPosition", m_PointLight.Position);
    m_DefaultShader->SetVec3("u_PointLightColor", m_PointLight.Color * m_PointLight.Intensity);
    m_DefaultShader->SetFloat("u_PointLightRadius", glm::max(m_PointLight.Radius, 0.001f));

    // GameObject binds material, sets MVP and draws mesh
    if (m_CubeObject)
    {
        m_CubeObject->Draw(view, projection);
    }

    RenderGizmos(projection * view);
}

void Engine::RenderGizmos(const glm::mat4& viewProjection)
{
    constexpr float gizmoSize = 0.08f;

    glm::mat4 model = glm::translate(glm::mat4(1.0f), m_PointLight.Position);
    model = glm::scale(model, glm::vec3(gizmoSize));

    m_GizmoShader->Use();
    m_GizmoShader->SetMat4("u_MVP", viewProjection * model);
    m_GizmoShader->SetVec3("u_Color", m_PointLight.Color);
    m_SphereMesh->Draw();
}