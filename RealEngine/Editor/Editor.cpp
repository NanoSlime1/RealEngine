#include "Editor.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <cfloat>
#include "Core/InputSystem.h"
#include "Scene/Raycast.h"

void Editor::Initialize(GLFWwindow* window)
{
    m_ImGuiLayer.Initialize(window);
    RegisterSettings();
}

void Editor::Shutdown()
{
    m_ImGuiLayer.Shutdown();
}

void Editor::BeginFrame()
{
    m_ImGuiLayer.BeginFrame();
}

void Editor::Update(float deltaTime, bool canFlyCamera)
{
    if (InputSystem::IsKeyJustPressed(GLFW_KEY_F1))
    {
        m_IsVisible = !m_IsVisible;
    }

    if (InputSystem::IsKeyJustPressed(GLFW_KEY_F5))
    {
        m_IsPlaying = !m_IsPlaying;
    }

    // Like in UE: free camera
    if (InputSystem::IsKeyJustPressed(GLFW_KEY_F8))
    {
        m_UseEditorCamera = !m_UseEditorCamera;
    }

    // Hold RMB to fly the camera, like in UE
    bool wantsCameraControl = canFlyCamera
        && InputSystem::IsMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT)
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
                  DirectionalLight& sun, PointLight& pointLight, RenderSettings& renderSettings)
{
    if (!m_IsVisible)
    {
        DrawShowEditorButton();
        return;
    }
    
    DrawMenuBar();
    
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    if (m_PanelVisible["Debug"])
    {
        m_DebugPanel.Draw(sun, pointLight);
    }
    if (m_PanelVisible["Hierarchy"])
    {
        m_HierarchyPanel.Draw(sceneRoot);
    }
    if (m_PanelVisible["Inspector"])
    {
        m_InspectorPanel.Draw(m_HierarchyPanel.GetSelected().get());
    }
    if (m_PanelVisible["ECS"])
    {
        m_EcsPanel.Draw(entityManager);
    }
    if (m_PanelVisible["Render Settings"])
    {
        m_RenderSettingsPanel.Draw(renderSettings);
    }
    if (m_PanelVisible["Profiler"])
    {
        m_ProfilerPanel.Draw();
    }

    for (CustomPanel& panel : m_CustomPanels)
    {
        if (m_PanelVisible[panel.Name])
        {
            panel.Draw();
        }
    }
}

void Editor::PickObject(const std::shared_ptr<GameObject>& sceneRoot, const Camera& camera)
{
    if (!m_IsVisible || !ImGui::IsMouseClicked(ImGuiMouseButton_Left) || m_ImGuiLayer.WantsMouse() || m_IsCameraControlled)
    {
        return;
    }

    // With viewports enabled the mouse position is in desktop coordinates
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 mouse = ImGui::GetMousePos();

    glm::vec3 origin;
    glm::vec3 direction;
    camera.ScreenPointToRay(mouse.x - viewport->Pos.x, mouse.y - viewport->Pos.y,
                            viewport->Size.x, viewport->Size.y, origin, direction);

    std::shared_ptr<GameObject> hit;
    float closest = FLT_MAX;
    Raycast(sceneRoot, glm::mat4(1.0f), origin, direction, hit, closest);

    // A click on empty space clears the selection
    m_HierarchyPanel.SetSelected(hit);
}

void Editor::AddPanel(const std::string& name, std::function<void()> draw)
{
    m_CustomPanels.push_back({ name, std::move(draw) });
    m_PanelVisible[name] = true;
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

void Editor::RegisterSettings()
{
    ImGuiSettingsHandler handler;
    handler.TypeName = "EditorPanels";
    handler.TypeHash = ImHashStr("EditorPanels");
    handler.UserData = this;
    
    handler.ReadOpenFn = [](ImGuiContext*, ImGuiSettingsHandler* handler, const char*) -> void*
    {
        return handler->UserData;
    };

    handler.ReadLineFn = [](ImGuiContext*, ImGuiSettingsHandler*, void* entry, const char* line)
    {
        const std::string text = line;
        const size_t separator = text.find('=');
        if (separator == std::string::npos)
        {
            return;
        }

        Editor* editor = static_cast<Editor*>(entry);
        editor->m_PanelVisible[text.substr(0, separator)] = text.substr(separator + 1) == "1";
    };

    handler.WriteAllFn = [](ImGuiContext*, ImGuiSettingsHandler* handler, ImGuiTextBuffer* buffer)
    {
        Editor* editor = static_cast<Editor*>(handler->UserData);
        buffer->appendf("[EditorPanels][Open]\n");
        for (const auto& [name, isVisible] : editor->m_PanelVisible)
        {
            buffer->appendf("%s=%d\n", name.c_str(), isVisible);
        }
    };
    
    ImGui::AddSettingsHandler(&handler);
}

void Editor::DrawMenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("Window"))
        {
            for (auto& [name, isVisible] : m_PanelVisible)
            {
                ImGui::MenuItem(name.c_str(), nullptr, &isVisible);
            }

            ImGui::Separator();
            ImGui::MenuItem("Show editor", "F1", &m_IsVisible);
            ImGui::MenuItem("Play", "F5", &m_IsPlaying);
            ImGui::MenuItem("Editor camera", "F8", &m_UseEditorCamera);
            ImGui::EndMenu();
        }

        const char* text = m_IsPlaying ? "Stop" : "Play";
        if (ImGui::Button(text))
        {
            m_IsPlaying = !m_IsPlaying;
        }
        
        ImGui::EndMainMenuBar();
    }
}

void Editor::EndFrame()
{
    m_ImGuiLayer.EndFrame();
}
