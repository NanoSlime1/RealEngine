#include "ECSPanel.h"

#include <imgui.h>
#include <string>

#include "ECS/EntityManager.h"

void ECSPanel::Draw(const ECS::EntityManager& entityManager)
{
    const ImVec2 origin = ImGui::GetMainViewport()->Pos;
    ImGui::SetNextWindowPos(ImVec2(origin.x + 100.0f, origin.y + 100.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("ECS");
    
    ImGui::Text("Entities: %u", entityManager.GetAliveEntityCount());
    ImGui::Text("Archetypes: %d", static_cast<int>(entityManager.GetArchetypes().size()));
    
    if (ImGui::BeginTable("Archetypes", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
    {
        ImGui::TableSetupColumn("Components");
        ImGui::TableSetupColumn("Entities");
        ImGui::TableSetupColumn("Memory");
        ImGui::TableHeadersRow();
        
        const auto& archetypes = entityManager.GetArchetypes();
        for (int i = 0; i < static_cast<int>(archetypes.size()); ++i)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            
            std::string label;
            size_t entitySize = 0;
            for (ECS::ComponentTypeId type : archetypes[i]->GetSignature())
            {
                if (!label.empty())
                {
                    label += ", ";
                }
                label += ECS::GetComponentInfo(type).Name;
                entitySize += ECS::GetComponentInfo(type).Size;
            }

            if (label.empty())
            {
                label = "(empty)";
            }
            
            bool isSelected = (i == m_SelectedArchetype);
            if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns))
            {
                m_SelectedArchetype = i;
            }
            
            ImGui::TableNextColumn();
            ImGui::Text("%u", archetypes[i]->GetEntitiesSize());

            ImGui::TableNextColumn();
            size_t memory = entitySize * archetypes[i]->GetEntitiesSize();
            ImGui::Text("%.1f KB", memory / 1024.0f);
        }

        ImGui::EndTable();
    }
    
    const auto& archetypes = entityManager.GetArchetypes();
    if (m_SelectedArchetype >= 0 && m_SelectedArchetype < static_cast<int>(archetypes.size()))
    {
        const std::vector<ECS::Entity>& entities = archetypes[m_SelectedArchetype]->GetEntities();
        ImGui::SeparatorText("Entities");
        
        ImGui::BeginChild("EntityList", ImVec2(0.0f, 200.0f), ImGuiChildFlags_Borders);
        
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(entities.size()));
        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row)
            {
                const ECS::Entity& entity = entities[row];
                ImGui::Text("Entity %u (gen %u)", entity.Index, entity.Generation);
            }
        }
        
        ImGui::EndChild();
    }
    
    ImGui::End();
}
