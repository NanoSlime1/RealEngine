#pragma once

#include <memory>

#include "Core/Camera.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/Panels/DebugPanel.h"
#include "Editor/Panels/HierarchyPanel.h"
#include "Editor/Panels/InspectorPanel.h"
#include "Scene/DirectionalLight.h"
#include "Scene/GameObject.h"
#include "Scene/PointLight.h"

struct GLFWwindow;

class Editor
{
public:
    // Call after InputSystem::Initialize
    void Initialize(GLFWwindow* window);
    void Shutdown();

    void BeginFrame();
    void Update(float deltaTime);
    void Draw(const std::shared_ptr<GameObject>& sceneRoot, DirectionalLight& sun, PointLight& pointLight);
    void EndFrame();

    Camera& GetCamera() { return m_Camera; }

private:
    ImGuiLayer m_ImGuiLayer;
    DebugPanel m_DebugPanel;
    HierarchyPanel m_HierarchyPanel;
    InspectorPanel m_InspectorPanel;

    Camera m_Camera{ glm::vec3(0.0f, 0.0f, 5.0f) };
    bool m_IsCameraControlled = false;
};
