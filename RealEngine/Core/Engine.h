#pragma once

#include <string>
#include <memory>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "Core/Camera.h"
#include "Core/Window.h"
#include "ECS/EntityManager.h"
#include "Scene/Components.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/Panels/DebugPanel.h"
#include "Editor/Panels/HierarchyPanel.h"
#include "Editor/Panels/InspectorPanel.h"
#include "Scene/GameObject.h"
#include "Scene/DirectionalLight.h"
#include "Scene/PointLight.h"
#include "Renderer/Buffers/ShaderStorageBuffer.h"
#include "Renderer/Core/Mesh.h"
#include "Renderer/Core/ShadowMap.h"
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
    void RenderGizmos(const glm::mat4& viewProjection);
    void RenderShadowMap(const glm::mat4& lightSpaceMatrix);
    glm::mat4 ComputeLightSpaceMatrix(const glm::vec3& lightDirection) const;

    void Shutdown();

private:
    WindowSettings m_WindowSettings;
    Window m_Window;
    ImGuiLayer m_ImGuiLayer;
    DebugPanel m_DebugPanel;
    HierarchyPanel m_HierarchyPanel;
    InspectorPanel m_InspectorPanel;
    bool m_IsRunning;
    bool m_IsCameraControlled = false;

    float m_LastFrameTime;
    
    std::unique_ptr<Camera> m_Camera;
    std::shared_ptr<GameObject> m_SceneRoot;
    std::shared_ptr<GameObject> m_CubeObject;

    std::shared_ptr<Shader> m_DefaultShader;
    DirectionalLight m_Sun;
    PointLight m_PointLight;

    std::shared_ptr<Shader> m_GizmoShader;
    std::shared_ptr<Mesh> m_SphereMesh;

    std::shared_ptr<Shader> m_ShadowDepthShader;
    std::unique_ptr<ShadowMap> m_ShadowMap;

    std::shared_ptr<Shader> m_InstancedShader;
    std::shared_ptr<Shader> m_ShadowDepthInstancedShader;
    std::unique_ptr<ShaderStorageBuffer> m_InstanceBuffer;
    
    std::vector<glm::mat4> m_InstanceMatrices;

    std::shared_ptr<Mesh> m_UnitMesh;
    std::shared_ptr<Material> m_UnitMaterial;
    
    ECS::EntityManager m_EntityManager;
};