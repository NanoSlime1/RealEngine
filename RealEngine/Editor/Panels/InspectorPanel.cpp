#include "InspectorPanel.h"

#include <imgui.h>

#include "Scene/GameObject.h"

void InspectorPanel::Draw(GameObject* selected)
{
    const float panelWidth = 340.0f;
    ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x - panelWidth - 10.0f, 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(panelWidth, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Inspector");

    if (!selected)
    {
        ImGui::TextDisabled("Select an object in the Hierarchy");
        ImGui::End();
        return;
    }

    ImGui::Text("%s", selected->GetName().c_str());

    ImGui::SeparatorText("Transform");
    Transform& transform = selected->GetTransform();
    ImGui::DragFloat3("Position", &transform.Position.x, 0.05f);
    ImGui::DragFloat3("Rotation", &transform.Rotation.x, 0.5f);
    ImGui::DragFloat3("Scale", &transform.Scale.x, 0.01f);

    ImGui::SeparatorText("Rendering");
    ImGui::Text("Mesh: %s", selected->GetMesh() ? "yes" : "none");
    ImGui::Text("Material: %s", selected->GetMaterial() ? "yes" : "none");
    ImGui::Text("Children: %zu", selected->GetChildren().size());

    ImGui::End();
}
