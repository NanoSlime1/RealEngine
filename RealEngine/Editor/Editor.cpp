#include "Editor.h"

#include <imgui.h>

#include "Core/InputSystem.h"

void Editor::Initialize(GLFWwindow* window)
{
    m_ImGuiLayer.Initialize(window);
}

void Editor::Shutdown()
{
    m_ImGuiLayer.Shutdown();
}

void Editor::BeginFrame()
{
    m_ImGuiLayer.BeginFrame();
}

void Editor::Update(float deltaTime)
{
    if (InputSystem::IsKeyJustPressed(GLFW_KEY_F1))
    {
        m_IsVisible = !m_IsVisible;
    }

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
        m_Camera.Update(deltaTime);
    }
}

void Editor::Draw(const std::shared_ptr<GameObject>& sceneRoot, const ECS::EntityManager& entityManager,
                  DirectionalLight& sun, PointLight& pointLight)
{
    if (!m_IsVisible)
    {
        DrawShowEditorButton();
        return;
    }
    
    DrawMenuBar();
    
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    if (m_ShowDebug)
    {
        m_DebugPanel.Draw(sun, pointLight);
    }
    if (m_ShowHierarchy)
    {
        m_HierarchyPanel.Draw(sceneRoot);
    }
    if (m_ShowInspector)
    {
        m_InspectorPanel.Draw(m_HierarchyPanel.GetSelected().get());
    }
    if (m_ShowEcs)
    {
        m_EcsPanel.Draw(entityManager);
    }
}

void Editor::DrawShowEditorButton()
{
    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize;

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->Pos);
    ImGui::SetNextWindowBgAlpha(0.3f);
    ImGui::Begin("##ShowEditor", nullptr, flags);

    if (ImGui::ArrowButton("##ShowEditorButton", ImGuiDir_Right))
    {
        m_IsVisible = true;
    }
    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip("Show editor (F1)");
    }

    ImGui::End();
}

void Editor::DrawMenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("Window"))
        {
            ImGui::MenuItem("Debug", nullptr, &m_ShowDebug);
            ImGui::MenuItem("Hierarchy", nullptr, &m_ShowHierarchy);
            ImGui::MenuItem("Inspector", nullptr, &m_ShowInspector);
            ImGui::MenuItem("ECS", nullptr, &m_ShowEcs);
            ImGui::Separator();
            ImGui::MenuItem("Show editor", "F1", &m_IsVisible);
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
}

void Editor::EndFrame()
{
    m_ImGuiLayer.EndFrame();
}
