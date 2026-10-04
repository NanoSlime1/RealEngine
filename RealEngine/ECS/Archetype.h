#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "ECS/ComponentType.h"
#include "ECS/Entity.h"

namespace ECS
{
    class Archetype
    {
    public:
        Archetype(std::vector<ComponentTypeId> signature);

        const std::vector<ComponentTypeId>& GetSignature() const { return m_Signature; }
        bool Has(ComponentTypeId type) const;
        bool HasAll(const std::vector<ComponentTypeId>& types) const;
        uint32_t AddRow(Entity entity);
        Entity RemoveRow(uint32_t row);

        void* GetComponent(ComponentTypeId type, uint32_t row);
        void* GetColumnData(ComponentTypeId type);

        template <typename T>
        T* GetColumn()
        {
            return static_cast<T*>(GetColumnData(GetComponentTypeId<T>()));
        }

        uint32_t GetEntitiesSize() const { return static_cast<uint32_t>(m_Entities.size()); }
        const std::vector<Entity>& GetEntities() const { return m_Entities; }
    private:
        struct Column
        {
            ComponentTypeId Type = 0;
            size_t ElementSize = 0;
            std::vector<std::byte> Data;
        };

        int FindColumn(ComponentTypeId type) const;

    private:
        std::vector<ComponentTypeId> m_Signature;
        
        std::vector<Column> m_Columns;
        std::vector<Entity> m_Entities;
    };
}