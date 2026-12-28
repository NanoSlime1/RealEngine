#include "Editor.h"

#include <imgui_internal.h>
#include <cfloat>
#include <filesystem>
#include <glm/gtc/type_ptr.hpp>
#include "Core/InputSystem.h"
#include "Core/Utils/FileSystem.h"
#include "Scene/Raycast.h"
#include "Scene/SceneFile.h"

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
    
    // W and E also move the flying camera, so the gizmo keys wait until RMB is released
    else if (!ImGui::GetIO().WantTextInput && !ImGuizmo::IsUsing())
    {
        if (InputSystem::IsKeyJustPressed(GLFW_KEY_W))
        {
            m_GizmoOperation = ImGuizmo::TRANSLATE;
        }
        if (InputSystem::IsKeyJustPressed(GLFW_KEY_E))
        {
            m_GizmoOperation = ImGuizmo::ROTATE;
        }
        if (InputSystem::IsKeyJustPressed(GLFW_KEY_R))
        {
            m_GizmoOperation = ImGuizmo::SCALE;
        }
    }
}

void Editor::Draw(const std::shared_ptr<GameObject>& sceneRoot, const ECS::EntityManager& entityManager,
                  DirectionalLight& sun, RenderSettings& renderSettings,
                  const std::shared_ptr<Shader>& shader)
{
    if (!m_IsVisible)
    {
        DrawShowEditorButton();
        return;
    }
    
    if (!m_IsPlaying && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Delete, false))
    {
        DeleteSelected(*sceneRoot);
    }

    DrawMenuBar(*sceneRoot, sun, shader);
    
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    if (m_PanelVisible["Debug"])
    {
        m_DebugPanel.Draw(sun);
    }
    if (m_PanelVisible["Hierarchy"])
    {
        const HierarchyPanel::Change change = m_HierarchyPanel.Draw(sceneRoot, !m_IsPlaying);
        if (change.IsNewFolder)
        {
            AddObject(*sceneRoot, "folder", "Folder", shader);
        }
        else if (change.Object && !m_IsPlaying)
        {
            ApplyChange(*sceneRoot, change);
        }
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

static bool FindWorldMatrix(const GameObject& node, const GameObject* target, const glm::mat4& parentMatrix,
                            glm::mat4& outWorld, glm::mat4& outParent)
{
    glm::mat4 world = parentMatrix * node.GetTransform().GetModelMatrix();
    if (&node == target)
    {
        outWorld = world;
        outParent = parentMatrix;
        return true;
    }

    for (const auto& child : node.GetChildren())
    {
        if (FindWorldMatrix(*child, target, world, outWorld, outParent))
        {
            return true;
        }
    }
    return false;
}

void Editor::DrawGizmo(const std::shared_ptr<GameObject>& sceneRoot, const Camera& camera) const
{
    std::shared_ptr<GameObject> selected = GetSelected();
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    
    // A folder stays at zero, so moving objects in and out never shifts them
    if (!m_IsVisible || !selected || selected->GetSource() == "folder" || viewport->Size.y <= 0.0f)
    {
        return;
    }

    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(viewport->Size.x / viewport->Size.y);
    glm::mat4 matrix(1.0f);
    glm::mat4 parentMatrix(1.0f);
    FindWorldMatrix(*sceneRoot, selected.get(), glm::mat4(1.0f), matrix, parentMatrix);

    ImGuizmo::BeginFrame();
    ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList(ImGui::GetMainViewport()));
    ImGuizmo::SetRect(viewport->Pos.x, viewport->Pos.y, viewport->Size.x, viewport->Size.y);
    
    bool isChanged = ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection),
                         m_GizmoOperation, ImGuizmo::WORLD, glm::value_ptr(matrix));

    if (isChanged)
    {
        glm::mat4 local = inverse(parentMatrix) * matrix;
        Transform& transform = selected->GetTransform();

        // Only the dragged part is written, so moving never rewrites the angles
        if (m_GizmoOperation == ImGuizmo::TRANSLATE)
        {
            transform.Position = local[3];
            return;
        }

        glm::vec3 scale(glm::length(local[0]), glm::length(local[1]), glm::length(local[2]));
        if (m_GizmoOperation == ImGuizmo::SCALE)
        {
            transform.Scale = scale;
            return;
        }

        glm::mat4 rotation(1.0f);
        rotation[0] = local[0] / scale.x;
        rotation[1] = local[1] / scale.y;
        rotation[2] = local[2] / scale.z;

        glm::vec3 angles;
        glm::extractEulerAngleXYZ(rotation, angles.x, angles.y, angles.z);
        transform.Rotation = glm::degrees(angles);
    }
}

void Editor::PickObject(const std::shared_ptr<GameObject>& sceneRoot, const Camera& camera)
{
    if (!m_IsVisible || !ImGui::IsMouseClicked(ImGuiMouseButton_Left) || m_ImGuiLayer.WantsMouse() || m_IsCameraControlled || (GetSelected() && ImGuizmo::IsOver()))
    {
        return;
    }
    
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

void Editor::DrawMenuBar(GameObject& sceneRoot, DirectionalLight& sun, const std::shared_ptr<Shader>& shader)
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
        
        if (ImGui::BeginMenu("Add", !m_IsPlaying))
        {
            DrawAddMenu(sceneRoot, shader);
            ImGui::EndMenu();
        }

        // The game moves objects while playing, that state is not the scene
        ImGui::BeginDisabled(m_IsPlaying);
        if (ImGui::Button("Save"))
        {
            SaveScene(SceneFilePath, sceneRoot, sun);
        }
        if (ImGui::Button("Load"))
        {
            LoadScene(SceneFilePath, sceneRoot, sun, shader);
        }
        ImGui::EndDisabled();

        ImGui::EndMainMenuBar();
    }
}

void Editor::DrawAddMenu(GameObject& sceneRoot, const std::shared_ptr<Shader>& shader)
{
    if (ImGui::MenuItem("Sphere"))
    {
        AddObject(sceneRoot, "sphere", "Sphere", shader);
    }
    if (ImGui::MenuItem("Plane"))
    {
        AddObject(sceneRoot, "plane", "Plane", shader);
    }

    if (ImGui::MenuItem("Point Light"))
    {
        AddObject(sceneRoot, "light", "Point Light", shader);
    }

    if (ImGui::BeginMenu("Model"))
    {
        const std::filesystem::path folder = FileSystem::GetModelPath("");
        std::error_code error;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(folder, error))
        {
            const std::filesystem::path extension = entry.path().extension();
            if (extension != ".obj" && extension != ".fbx" && extension != ".gltf" && extension != ".glb")
            {
                continue;
            }

            const std::string file = entry.path().lexically_relative(folder).generic_string();
            if (ImGui::MenuItem(file.c_str()))
            {
                AddObject(sceneRoot, "model " + file, entry.path().stem().string(), shader);
            }
        }
        ImGui::EndMenu();
    }
}

void Editor::AddObject(GameObject& sceneRoot, const std::string& source, const std::string& name,
                       const std::shared_ptr<Shader>& shader)
{
    std::shared_ptr<GameObject> object = CreateSceneObject(source, shader);
    if (!object)
    {
        return;
    }
    
    object->SetName(UniqueChildName(sceneRoot, name));

    if (source != "folder")
    {
        object->transform.Position = m_Camera.Position + m_Camera.Front * 5.0f;
    }
    sceneRoot.AddChild(object);
    m_HierarchyPanel.SetSelected(object);
}

void Editor::ApplyChange(GameObject& sceneRoot, const HierarchyPanel::Change& change)
{
    GameObject* parent = nullptr;
    const GameObject* before = nullptr;
    if (!change.Target)
    {
        // A rename keeps the place
        parent = FindParent(sceneRoot, change.Object.get());
        before = parent ? NextSibling(*parent, change.Object.get()) : nullptr;
    }
    else if (change.Place == HierarchyPanel::Drop::Into)
    {
        parent = change.Target.get();
    }
    else
    {
        parent = FindParent(sceneRoot, change.Target.get());
        before = change.Target.get();
        if (parent && change.Place == HierarchyPanel::Drop::After)
        {
            before = NextSibling(*parent, before);
            if (before == change.Object.get())
            {
                before = NextSibling(*parent, before);
            }
        }
    }

    if (parent)
    {
        MoveSceneObject(sceneRoot, change.Object, *parent, change.Name, before);
    }
}

void Editor::DeleteSelected(GameObject& sceneRoot)
{
    // The game keeps pointers to the objects it made, so only editor ones can go
    std::shared_ptr<GameObject> selected = GetSelected();
    if (!selected || selected->GetSource().empty())
    {
        return;
    }

    if (selected->GetSource() == "folder")
    {
        DeleteSceneFolder(sceneRoot, selected);
        return;
    }

    if (GameObject* parent = FindParent(sceneRoot, selected.get()))
    {
        parent->RemoveChild(selected.get());
    }
}

void Editor::EndFrame()
{
    m_ImGuiLayer.EndFrame();
}
