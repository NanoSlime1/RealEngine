#include "Editor.h"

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

void Editor::Draw(const std::shared_ptr<GameObject>& sceneRoot, DirectionalLight& sun, PointLight& pointLight)
{
    m_DebugPanel.Draw(sun, pointLight);
    m_HierarchyPanel.Draw(sceneRoot);
    m_InspectorPanel.Draw(m_HierarchyPanel.GetSelected().get());
}

void Editor::EndFrame()
{
    m_ImGuiLayer.EndFrame();
}
