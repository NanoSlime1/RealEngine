#pragma once

#include <algorithm>
#include <cstdint>
#include <execution>
#include <map>
#include <memory>
#include <numeric>
#include <vector>

#include "ECS/Archetype.h"
#include "ECS/ComponentType.h"
#include "ECS/Entity.h"

namespace ECS
{
    class EntityManager
    {
    public:
        EntityManager();
        
        Entity CreateEntity();
        
        void DestroyEntity(Entity entity);
        bool IsAlive(Entity entity) const;
        
        const std::vector<std::unique_ptr<Archetype>>& GetArchetypes() const { return m_Archetypes; }
        uint32_t GetAliveEntityCount() const;
        
        template <typename T>
        T& AddComponent(Entity entity, const T& component = T{});
        
        template <typename T>
        void RemoveComponent(Entity entity);
        
        template <typename T>
        bool HasComponent(Entity entity) const;
        
        template <typename T>
        T& GetComponent(Entity entity);
        
        template <typename... Ts, typename Func>
        void ForEach(Func func);
        
        // func runs on many threads at once, so it must only write to its own entity's components
        template <typename... Ts, typename Func>
        void ParallelForEach(Func func);
        
    private:
        struct EntityRecord
        {
            Archetype* Owner = nullptr;
            uint32_t ArchetypeRow = 0;
            uint32_t Generation = 0;
        };
        
        // Same function, const version used for const functions, like HasComponent
        EntityRecord& GetRecord(Entity entity);
        const EntityRecord& GetRecord(Entity entity) const;
        
        Archetype* GetOrCreateArchetype(const std::vector<ComponentTypeId>& signature);
        void MoveEntity(Entity entity, Archetype* target);
        
    private:
        std::vector<EntityRecord> m_Records;
        
        // Free indices for reusing in CreateEntity
        std::vector<uint32_t> m_DestroyedEntityIndices;
        
        std::vector<std::unique_ptr<Archetype>> m_Archetypes;
        std::map<std::vector<ComponentTypeId>, Archetype*> m_ArchetypeBySignature;
    };

    template <typename T>
    bool EntityManager::HasComponent(Entity entity) const
    {
        const EntityRecord& record = GetRecord(entity);
        return record.Owner->Has(GetComponentTypeId<T>());
    }
    
    template <typename T>
    T& EntityManager::GetComponent(Entity entity)
    {
        EntityRecord& record = GetRecord(entity);
        return record.Owner->GetColumn<T>()[record.ArchetypeRow];
    }
    
    template <typename T>
    T& EntityManager::AddComponent(Entity entity, const T& component)
    {
        const ComponentTypeId type = GetComponentTypeId<T>();
        EntityRecord& record = GetRecord(entity);

        if (!record.Owner->Has(type))
        {
            // New set of components = current set + T
            std::vector<ComponentTypeId> signature = record.Owner->GetSignature();
            signature.push_back(type);
            
            MoveEntity(entity, GetOrCreateArchetype(signature));
        }
        
        T& stored = GetComponent<T>(entity);
        stored = component;
        return stored;
    }
    
    template <typename T>
    void EntityManager::RemoveComponent(Entity entity)
    {
        const ComponentTypeId type = GetComponentTypeId<T>();
        EntityRecord& record = GetRecord(entity);

        if (!record.Owner->Has(type))
        {
            return;
        }

        // New set of components = current set without T
        std::vector<ComponentTypeId> signature = record.Owner->GetSignature();
        signature.erase(std::find(signature.begin(), signature.end(), type));

        MoveEntity(entity, GetOrCreateArchetype(signature));
    }
    
    template <typename... Ts, typename Func>
    void EntityManager::ForEach(Func func)
    {
        const std::vector<ComponentTypeId> required = { GetComponentTypeId<Ts>()... };

        for (const std::unique_ptr<Archetype>& archetype : m_Archetypes)
        {
            if (!archetype->HasAll(required))
            {
                continue;
            }

            // Find the columns once per archetype, not once per entity
            std::tuple<Ts*...> columns = { archetype->GetColumn<Ts>()... };

            for (uint32_t row = 0; row < archetype->GetEntitiesSize(); row++)
            {
                func(std::get<Ts*>(columns)[row]...);
            }
        }
    }
    
    template <typename... Ts, typename Func>
    void EntityManager::ParallelForEach(Func func)
    {
        const std::vector<ComponentTypeId> required = { GetComponentTypeId<Ts>()... };

        int firstIndex = 0;
        std::vector<uint32_t> rows;
        for (const std::unique_ptr<Archetype>& archetype : m_Archetypes)
        {
            if (!archetype->HasAll(required))
            {
                continue;
            }

            std::tuple<Ts*...> columns = { archetype->GetColumn<Ts>()... };

            rows.resize(archetype->GetEntitiesSize());
            std::iota(rows.begin(), rows.end(), 0u);

            std::for_each(std::execution::par, rows.begin(), rows.end(), [&](uint32_t row)
            {
                func(firstIndex + static_cast<int>(row), std::get<Ts*>(columns)[row]...);
            });

            firstIndex += static_cast<int>(rows.size());
        }
    }
}
