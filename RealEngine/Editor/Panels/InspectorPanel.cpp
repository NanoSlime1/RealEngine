#include "InspectorPanel.h"

#include <imgui.h>

#include "Scene/GameObject.h"

namespace
{
    void DrawVec3Control(const char* label, glm::vec3& values, float speed, float resetValue)
    {
        struct Axis
        {
            const char* Name;
            float* Value;
            ImVec4 Color;
            ImVec4 HoverColor;
        };

        const Axis axes[3] = {
            { "X", &values.x, ImVec4(0.75f, 0.20f, 0.20f, 1.0f), ImVec4(0.90f, 0.30f, 0.30f, 1.0f) },
            { "Y", &values.y, ImVec4(0.25f, 0.60f, 0.20f, 1.0f), ImVec4(0.35f, 0.75f, 0.30f, 1.0f) },
            { "Z", &values.z, ImVec4(0.20f, 0.40f, 0.80f, 1.0f), ImVec4(0.30f, 0.50f, 0.95f, 1.0f) },
        };

        ImGui::PushID(label);

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine(80.0f);

        const float buttonWidth = ImGui::GetFrameHeight();
        const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
        const float fieldWidth = (ImGui::GetContentRegionAvail().x - 3.0f * buttonWidth - 2.0f * gap) / 3.0f;

        for (int i = 0; i < 3; i++)
        {
            const Axis& axis = axes[i];
            if (i > 0)
            {
                ImGui::SameLine(0.0f, gap);
            }

            ImGui::PushStyleColor(ImGuiCol_Button, axis.Color);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, axis.HoverColor);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, axis.Color);
            if (ImGui::Button(axis.Name, ImVec2(buttonWidth, 0.0f)))
            {
                *axis.Value = resetValue;
            }
            ImGui::PopStyleColor(3);
            ImGui::SetItemTooltip("Reset %s to %.1f", axis.Name, resetValue);

            ImGui::SameLine(0.0f, 0.0f);
            ImGui::SetNextItemWidth(fieldWidth);
            ImGui::PushID(i);
            ImGui::DragFloat("##value", axis.Value, speed, 0.0f, 0.0f, "%.2f");
            ImGui::PopID();
        }

        ImGui::PopID();
    }
}

void InspectorPanel::Draw(GameObject* selected)
{
    const float panelWidth = 340.0f;
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + viewport->Size.x - panelWidth - 10.0f, viewport->Pos.y + 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(panelWidth, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Inspector");

    if (!selected)
    {
        ImGui::TextDisabled("Select an object in the Hierarchy");
        ImGui::End();
        return;
    }

    ImGui::Text("%s", selected->GetName().c_str());

    if (selected->GetSource() == "folder")
    {
        ImGui::Text("Folder, objects: %zu", selected->GetChildren().size());
        ImGui::End();
        return;
    }

    ImGui::SeparatorText("Transform");
    Transform& transform = selected->GetTransform();
    DrawVec3Control("Position", transform.Position, 0.05f, 0.0f);
    DrawVec3Control("Rotation", transform.Rotation, 0.5f, 0.0f);
    DrawVec3Control("Scale", transform.Scale, 0.01f, 1.0f);

    if (std::shared_ptr<PointLight> light = selected->GetLight())
    {
        ImGui::SeparatorText("Point Light");
        ImGui::ColorEdit3("Color", &light->Color.x);
        ImGui::SliderFloat("Intensity", &light->Intensity, 0.0f, 10.0f);
        ImGui::SliderFloat("Radius", &light->Radius, 0.1f, 20.0f);
    }

    ImGui::SeparatorText("Rendering");
    ImGui::Text("Mesh: %s", selected->GetMesh() ? "yes" : "none");
    ImGui::Text("Material: %s", selected->GetMaterial() ? "yes" : "none");
    ImGui::Text("Children: %zu", selected->GetChildren().size());

    ImGui::End();
}
