#include "EntityManager.h"

#include <algorithm>
#include <cassert>
#include <cstring>

namespace ECS
{
    EntityManager::EntityManager()
    {
        // New entities start here, before they get any components
        GetOrCreateArchetype({});
    }

    Entity EntityManager::CreateEntity()
    {
        uint32_t index;
        if (!m_DestroyedEntityIndices.empty())
        {
            index = m_DestroyedEntityIndices.back();
            m_DestroyedEntityIndices.pop_back();
        }
        else
        {
            index = static_cast<uint32_t>(m_Records.size());
            m_Records.push_back({});
        }

        EntityRecord& record = m_Records[index];
        Entity entity{ index, record.Generation };

        record.Owner = GetOrCreateArchetype({});
        record.ArchetypeRow = record.Owner->AddRow(entity);
        return entity;
    }
    
    void EntityManager::DestroyEntity(Entity entity)
    {
        EntityRecord& record = GetRecord(entity);

        Entity moved = record.Owner->RemoveRow(record.ArchetypeRow);
        if (!moved.IsNull())
        {
            m_Records[moved.Index].ArchetypeRow = record.ArchetypeRow;
        }

        record.Owner = nullptr;
        record.Generation++;
        m_DestroyedEntityIndices.push_back(entity.Index);
    }

    bool EntityManager::IsAlive(Entity entity) const
    {
        return entity.Index < m_Records.size()
            && m_Records[entity.Index].Owner != nullptr
            && m_Records[entity.Index].Generation == entity.Generation;
    }

    uint32_t EntityManager::GetAliveEntityCount() const
    {
        return static_cast<uint32_t>(m_Records.size() - m_DestroyedEntityIndices.size());
    }

    EntityManager::EntityRecord& EntityManager::GetRecord(Entity entity)
    {
        assert(IsAlive(entity));
        return m_Records[entity.Index];
    }

    const EntityManager::EntityRecord& EntityManager::GetRecord(Entity entity) const
    {
        assert(IsAlive(entity));
        return m_Records[entity.Index];
    }

    Archetype* EntityManager::GetOrCreateArchetype(const std::vector<ComponentTypeId>& signature)
    {
        std::vector<ComponentTypeId> sorted = signature;
        std::sort(sorted.begin(), sorted.end());

        auto it = m_ArchetypeBySignature.find(sorted);
        if (it != m_ArchetypeBySignature.end())
        {
            return it->second;
        }

        m_Archetypes.push_back(std::make_unique<Archetype>(sorted));
        Archetype* archetype = m_Archetypes.back().get();
        m_ArchetypeBySignature[sorted] = archetype;
        return archetype;
    }

    void EntityManager::MoveEntity(Entity entity, Archetype* target)
    {
        EntityRecord& record = GetRecord(entity);
        Archetype* source = record.Owner;
        uint32_t oldRow = record.ArchetypeRow;

        uint32_t newRow = target->AddRow(entity);

        // Copy the components both archetypes have, the rest is dropped or stays zero
        for (ComponentTypeId type : source->GetSignature())
        {
            if (target->Has(type))
            {
                std::memcpy(target->GetComponent(type, newRow),
                            source->GetComponent(type, oldRow),
                            GetComponentInfo(type).Size);
            }
        }

        Entity moved = source->RemoveRow(oldRow);
        if (!moved.IsNull())
        {
            m_Records[moved.Index].ArchetypeRow = oldRow;
        }

        record.Owner = target;
        record.ArchetypeRow = newRow;
    }
}