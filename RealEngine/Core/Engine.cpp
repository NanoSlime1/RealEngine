#include "Engine.h"
#include "Core/InputSystem.h"
#include "Core/Utils/FileSystem.h"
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
    m_SceneRoot.reset();
    m_CubeObject.reset();
    m_Camera.reset();
    
    m_DefaultShader.reset();
    m_GizmoShader.reset();
    m_SphereMesh.reset();
    m_ShadowDepthShader.reset();
    m_ShadowMap.reset();

    m_InstancedShader.reset();
    m_ShadowDepthInstancedShader.reset();
    m_InstanceBuffer.reset();

    m_UnitMesh.reset();
    m_UnitMaterial.reset();
    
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
    
    //Create Shaders
    m_DefaultShader = std::make_shared<Shader>(
        FileSystem::GetShaderPath("default.vert").c_str(),
        FileSystem::GetShaderPath("default.frag").c_str()
    );

    m_GizmoShader = std::make_shared<Shader>(
        FileSystem::GetShaderPath("gizmo.vert").c_str(),
        FileSystem::GetShaderPath("gizmo.frag").c_str()
    );
    m_SphereMesh = Primitives::CreateSphere();

    m_ShadowDepthShader = std::make_shared<Shader>(
        FileSystem::GetShaderPath("shadow_depth.vert").c_str(),
        FileSystem::GetShaderPath("shadow_depth.frag").c_str()
    );
    m_ShadowMap = std::make_unique<ShadowMap>(2048);

    m_InstancedShader = std::make_shared<Shader>(
        FileSystem::GetShaderPath("instanced.vert").c_str(),
        FileSystem::GetShaderPath("default.frag").c_str()
    );

    m_ShadowDepthInstancedShader = std::make_shared<Shader>(
        FileSystem::GetShaderPath("shadow_depth_instanced.vert").c_str(),
        FileSystem::GetShaderPath("shadow_depth.frag").c_str()
    );
    m_InstanceBuffer = std::make_unique<ShaderStorageBuffer>();

    m_SceneRoot = std::make_shared<GameObject>("Scene");

    m_CubeObject = ModelLoader::LoadModel("Content/Models/Backpack/backpack.obj", m_DefaultShader);
    
    if (!m_CubeObject)
    {
        std::cout << "[ERROR] ModelLoader returned nullptr!" << std::endl;
    }
    else
    {
        std::cout << "[SUCCESS] Model loaded and assigned to m_CubeObject!" << std::endl;
        m_SceneRoot->AddChild(m_CubeObject);
    }
    
    auto floorMaterial = std::make_shared<Material>(m_DefaultShader);
    floorMaterial->SetFloat("u_HasDiffuseMap", 0.0f);
    floorMaterial->SetFloat("u_HasSpecularMap", 0.0f);
    floorMaterial->SetFloat("u_HasNormalMap", 0.0f);
    floorMaterial->SetFloat("u_MixValue", 0.0f);

    auto floor = std::make_shared<GameObject>("Floor");
    floor->SetMesh(Primitives::CreatePlane(20.0f, glm::vec3(0.55f)));
    floor->SetMaterial(floorMaterial);
    floor->transform.Position.y = -1.75f; // bottom of the backpack model
    m_SceneRoot->AddChild(floor);
    
    if (m_CubeObject && !m_CubeObject->GetChildren().empty())
    {
        const std::shared_ptr<GameObject>& backpack = m_CubeObject->GetChildren()[0];
        m_UnitMesh = backpack->GetMesh();
        
        m_UnitMaterial = std::make_shared<Material>(*backpack->GetMaterial());
        m_UnitMaterial->SetShader(m_InstancedShader);
    }

    if (m_UnitMesh && m_UnitMaterial)
    {
        float spacing = 1.5f;
        float scale = 0.3f;
        for (int x = 0; x < 30; ++x)
        {
            for (int z = 0; z < 30; ++z)
            {
                ECS::Entity unit = m_EntityManager.CreateEntity();

                Transform unitTransform;
                
                unitTransform.Position = glm::vec3(x * spacing, -1.75f + 1.75f * scale, z * spacing);
                unitTransform.Scale = glm::vec3(scale);

                m_EntityManager.AddComponent<Transform>(unit, unitTransform);
                m_EntityManager.AddComponent<MeshRenderer>(unit, { m_UnitMesh.get(), m_UnitMaterial.get() });
                m_EntityManager.AddComponent<Velocity>(unit, { glm::vec3(0.0f, 0.0f, 1.0f) });
            }
        }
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
        m_HierarchyPanel.Draw(m_SceneRoot);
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
    // Hold RMB to fly the camera, like in UE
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
    
    m_EntityManager.ForEach<Transform, Velocity>([&](Transform& transform, Velocity& velocity)
    {
        transform.Position += velocity.Value * deltaTime;
    });
}

void Engine::Render()
{
    glm::vec3 lightDirection = glm::length(m_Sun.Direction) > 0.0001f
        ? glm::normalize(m_Sun.Direction)
        : glm::vec3(0.0f, -1.0f, 0.0f);
    
    m_InstanceMatrices.clear();
    m_EntityManager.ForEach<Transform, MeshRenderer>([&](Transform& transform, MeshRenderer& renderer)
    {
        m_InstanceMatrices.push_back(transform.GetModelMatrix());
    });
    
    m_InstanceBuffer->SetData(m_InstanceMatrices.data(), m_InstanceMatrices.size() * sizeof(glm::mat4));
    m_InstanceBuffer->Bind(0);

    // Shadow pass
    glm::mat4 lightSpaceMatrix = ComputeLightSpaceMatrix(lightDirection);
    RenderShadowMap(lightSpaceMatrix);

    // Main pass
    glViewport(0, 0, m_Window.GetWidth(), m_Window.GetHeight());
    glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = m_Camera->GetViewMatrix();
    glm::mat4 projection = m_Camera->GetProjectionMatrix(m_Window.GetAspectRatio());
    
    // Slots 0-2 are used by material textures
    constexpr unsigned int shadowMapSlot = 3;
    m_ShadowMap->BindTexture(shadowMapSlot);

    // Both shaders use default.frag, so both need the same lighting uniforms
    for (Shader* shader : { m_DefaultShader.get(), m_InstancedShader.get() })
    {
        shader->Use();
        shader->SetInt("u_ShadowMap", shadowMapSlot);
        shader->SetMat4("u_LightSpaceMatrix", lightSpaceMatrix);

        shader->SetVec3("u_LightDirection", lightDirection);
        shader->SetVec3("u_LightColor", m_Sun.Color * m_Sun.Intensity);

        shader->SetVec3("u_PointLightPosition", m_PointLight.Position);
        shader->SetVec3("u_PointLightColor", m_PointLight.Color * m_PointLight.Intensity);
        shader->SetFloat("u_PointLightRadius", glm::max(m_PointLight.Radius, 0.001f));
    }

    m_SceneRoot->Draw(view, projection);

    const unsigned int instanceCount = static_cast<unsigned int>(m_InstanceMatrices.size());
    if (instanceCount > 0)
    {
        m_UnitMaterial->Bind();
        m_InstancedShader->SetMat4("u_ViewProjection", projection * view);
        m_InstancedShader->SetVec3("u_ViewPos", m_Camera->Position);
        m_UnitMesh->DrawInstanced(instanceCount);
    }

    RenderGizmos(projection * view);
}

void Engine::RenderShadowMap(const glm::mat4& lightSpaceMatrix)
{
    m_ShadowMap->BeginRender();
    m_ShadowDepthShader->Use();
    m_SceneRoot->DrawDepth(*m_ShadowDepthShader, lightSpaceMatrix);
    
    if (!m_InstanceMatrices.empty())
    {
        m_ShadowDepthInstancedShader->Use();
        m_ShadowDepthInstancedShader->SetMat4("u_LightSpaceMatrix", lightSpaceMatrix);
        m_UnitMesh->DrawInstanced(static_cast<unsigned int>(m_InstanceMatrices.size()));
    }

    m_ShadowMap->EndRender();
}

glm::mat4 Engine::ComputeLightSpaceMatrix(const glm::vec3& lightDirection) const
{
    // Orthographic box around the scene, sized by hand for now
    constexpr float halfSize = 6.0f;
    constexpr float distance = 15.0f;
    const glm::vec3 center(0.0f, 0.5f, -1.0f);
    
    glm::vec3 up = std::abs(lightDirection.y) > 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

    glm::mat4 lightView = glm::lookAt(center - lightDirection * distance, center, up);
    glm::mat4 lightProjection = glm::ortho(-halfSize, halfSize, -halfSize, halfSize, 0.1f, distance * 2.0f);
    return lightProjection * lightView;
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