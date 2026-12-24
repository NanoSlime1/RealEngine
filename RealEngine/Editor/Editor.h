#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Core/Camera.h"
#include "Editor/ImGuiLayer.h"
#include "Editor/Panels/DebugPanel.h"
#include "Editor/Panels/ECSPanel.h"
#include "Editor/Panels/HierarchyPanel.h"
#include "Editor/Panels/InspectorPanel.h"
#include "Editor/Panels/ProfilerPanel.h"
#include "Editor/Panels/RenderSettingsPanel.h"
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
    void Update(float deltaTime, bool canFlyCamera);
    // Selects the clicked object, camera is the one the scene is rendered with
    void PickObject(const std::shared_ptr<GameObject>& sceneRoot, const Camera& camera);
    void Draw(const std::shared_ptr<GameObject>& sceneRoot, const ECS::EntityManager& entityManager,
              DirectionalLight& sun, PointLight& pointLight, RenderSettings& renderSettings);
    void EndFrame();

    Camera& GetCamera() { return m_Camera; }
    bool IsUsingEditorCamera() const { return m_UseEditorCamera; }
    bool IsPlaying() const { return m_IsPlaying; }
    std::shared_ptr<GameObject> GetSelected() const { return m_HierarchyPanel.GetSelected(); }

    // Windows from the game, shown in the Window menu
    void AddPanel(const std::string& name, std::function<void()> draw);

private:
    struct CustomPanel
    {
        std::string Name;
        std::function<void()> Draw;
    };

    std::vector<CustomPanel> m_CustomPanels;

    ImGuiLayer m_ImGuiLayer;
    DebugPanel m_DebugPanel;
    HierarchyPanel m_HierarchyPanel;
    InspectorPanel m_InspectorPanel;
    ECSPanel m_EcsPanel;
    RenderSettingsPanel m_RenderSettingsPanel;
    ProfilerPanel m_ProfilerPanel;

    void DrawMenuBar();
    void DrawShowEditorButton();
    void RegisterSettings();

    bool m_IsVisible = true;
    
    // Name shown in the Window menu -> is the panel open, saved to imgui.ini
    std::map<std::string, bool> m_PanelVisible =
    {
        { "Debug", true },
        { "Hierarchy", true },
        { "Inspector", true },
        { "ECS", true },
        { "Render Settings", true },
        { "Profiler", true },
    };

    // Starts above the arena, looking down
    Camera m_Camera{ glm::vec3(0.0f, 8.0f, 12.0f), glm::vec3(0.0f, 1.0f, 0.0f), YAW, -30.0f };
    bool m_IsCameraControlled = false;
    bool m_UseEditorCamera = false;
    bool m_IsPlaying = false;
};
