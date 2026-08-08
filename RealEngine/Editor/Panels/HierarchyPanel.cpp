#include "HierarchyPanel.h"

#include <imgui.h>

#include "Scene/GameObject.h"

void HierarchyPanel::Draw(const std::shared_ptr<GameObject>& root)
{
    ImGui::SetNextWindowPos(ImVec2(10.0f, 300.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 250.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Hierarchy");

    if (root)
    {
        DrawNode(root);
    }
    else
    {
        ImGui::TextDisabled("Scene is empty");
    }

    ImGui::End();
}

void HierarchyPanel::DrawNode(const std::shared_ptr<GameObject>& node)
{
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;

    if (node->GetChildren().empty())
    {
        flags |= ImGuiTreeNodeFlags_Leaf;
    }

    if (m_Selected.lock() == node)
    {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    // The pointer is a unique ID, so objects with the same name don't clash
    bool isOpen = ImGui::TreeNodeEx(node.get(), flags, "%s", node->GetName().c_str());

    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
    {
        m_Selected = node;
    }

    if (isOpen)
    {
        for (const auto& child : node->GetChildren())
        {
            DrawNode(child);
        }
        ImGui::TreePop();
    }
}
