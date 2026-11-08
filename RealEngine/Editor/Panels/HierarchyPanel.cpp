#include "HierarchyPanel.h"

#include <imgui.h>

#include "Scene/GameObject.h"

void HierarchyPanel::Draw(const std::shared_ptr<GameObject>& root)
{
    const ImVec2 origin = ImGui::GetMainViewport()->Pos;
    ImGui::SetNextWindowPos(ImVec2(origin.x + 10.0f, origin.y + 300.0f), ImGuiCond_FirstUseEver);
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

    // Names can repeat, the pointer can't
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
