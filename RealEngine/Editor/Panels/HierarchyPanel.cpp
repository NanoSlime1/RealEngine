#include "HierarchyPanel.h"

#include <cstdio>
#include <imgui.h>

#include "Scene/GameObject.h"

static bool HasDescendant(const GameObject& node, const GameObject* target)
{
    for (const auto& child : node.GetChildren())
    {
        if (child.get() == target || HasDescendant(*child, target))
        {
            return true;
        }
    }

    return false;
}

HierarchyPanel::Change HierarchyPanel::Draw(const std::shared_ptr<GameObject>& root, bool canEdit)
{
    const ImVec2 origin = ImGui::GetMainViewport()->Pos;
    ImGui::SetNextWindowPos(ImVec2(origin.x + 10.0f, origin.y + 300.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 250.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Hierarchy");

    ImGui::BeginDisabled(!canEdit);
    if (ImGui::Button("+ Folder"))
    {
        m_Change.IsNewFolder = true;
    }
    ImGui::EndDisabled();

    if (root)
    {
        DrawNode(root);
        m_RevealSelected = false;
    }
    else
    {
        ImGui::TextDisabled("Scene is empty");
    }

    ImGui::End();
    
    Change change = m_Change;
    m_Change = {};
    return change;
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

    // Only once after a pick, so the branch can still be closed by hand
    if (m_RevealSelected && HasDescendant(*node, m_Selected.lock().get()))
    {
        ImGui::SetNextItemOpen(true);
    }

    const bool isFolder = node->GetSource() == "folder";
    // The game finds its own objects by name, so only editor ones can change
    const bool isEditable = !node->GetSource().empty();
    const bool isRenamed = m_Renamed.lock() == node;

    // A full width item would push the name field out of the window
    if (isRenamed)
    {
        flags &= ~ImGuiTreeNodeFlags_SpanAvailWidth;
    }
    if (isFolder)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.8f, 0.35f, 1.0f));
    }
    // Names can repeat, the pointer can't
    bool isOpen = ImGui::TreeNodeEx(node.get(), flags, "%s", isRenamed ? "" : node->GetName().c_str());
    if (isFolder)
    {
        ImGui::PopStyleColor();
    }

    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
    {
        m_Selected = node;
    }

    const bool wantsRename = (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        || (m_Selected.lock() == node && ImGui::IsKeyPressed(ImGuiKey_F2, false));
    if (isEditable && !isRenamed && wantsRename)
    {
        m_Renamed = node;
        m_FocusName = true;
        std::snprintf(m_NameBuffer, sizeof(m_NameBuffer), "%s", node->GetName().c_str());
    }

    if (isEditable && ImGui::BeginDragDropSource())
    {
        m_Dragged = node;
        ImGui::SetDragDropPayload("SceneObject", nullptr, 0);
        ImGui::Text("%s", node->GetName().c_str());
        ImGui::EndDragDropSource();
    }

    // Folders and the root take objects, editor objects can also be dropped between each other
    const bool isRoot = node->GetName() == "Scene";
    if ((isEditable || isRoot) && ImGui::BeginDragDropTarget())
    {
        std::shared_ptr<GameObject> dragged = m_Dragged.lock();
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const float height = (ImGui::GetMousePos().y - min.y) / (max.y - min.y);
        // A folder keeps its middle for dropping into it
        const float edge = isFolder ? 0.25f : 0.5f;

        Drop place = Drop::Into;
        if (!isRoot && height < edge)
        {
            place = Drop::Before;
        }
        else if (!isRoot && height >= 1.0f - edge)
        {
            place = Drop::After;
        }

        const ImGuiDragDropFlags accept = ImGuiDragDropFlags_AcceptBeforeDelivery
            | (place == Drop::Into ? 0 : ImGuiDragDropFlags_AcceptNoDrawDefaultRect);
        if (dragged && dragged != node && !HasDescendant(*dragged, node.get()))
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SceneObject", accept))
            {
                if (place != Drop::Into)
                {
                    const float y = place == Drop::Before ? min.y : max.y;
                    ImGui::GetWindowDrawList()->AddLine(ImVec2(min.x, y), ImVec2(max.x, y),
                        ImGui::GetColorU32(ImGuiCol_DragDropTarget), 2.0f);
                }
                if (payload->IsDelivery())
                {
                    m_Change = { dragged, node, place, dragged->GetName() };
                }
            }
        }
        ImGui::EndDragDropTarget();
    }

    if (isRenamed)
    {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.0f);
        if (m_FocusName)
        {
            ImGui::SetKeyboardFocusHere();
            m_FocusName = false;
        }

        const bool isEntered = ImGui::InputText("##Name", m_NameBuffer, sizeof(m_NameBuffer),
            ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
        // Clicking away keeps the name, Escape drops it
        if (isEntered || ImGui::IsItemDeactivated())
        {
            if (!ImGui::IsKeyPressed(ImGuiKey_Escape))
            {
                m_Change = { node, nullptr, Drop::Into, m_NameBuffer };
            }
            m_Renamed.reset();
        }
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
