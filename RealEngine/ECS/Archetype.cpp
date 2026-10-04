#include "Archetype.h"

#include <algorithm>
#include <cassert>
#include <cstring>

#include "Core/Utils/CoreDefines.h"

namespace ECS
{
    Archetype::Archetype(std::vector<ComponentTypeId> signature)
        : m_Signature(std::move(signature))
    {
        std::sort(m_Signature.begin(), m_Signature.end());

        m_Columns.reserve(m_Signature.size());
        for (ComponentTypeId type : m_Signature)
        {
            m_Columns.push_back({ type, GetComponentInfo(type).Size, {} });
        }
    }

    bool Archetype::Has(ComponentTypeId type) const
    {
        return FindColumn(type) != INDEX_NONE;
    }

    bool Archetype::HasAll(const std::vector<ComponentTypeId>& types) const
    {
        for (ComponentTypeId type : types)
        {
            if (!Has(type))
            {
                return false;
            }
        }
        return true;
    }

    uint32_t Archetype::AddRow(Entity entity)
    {
        for (Column& column : m_Columns)
        {
            // Make bigger every columns for one row
            column.Data.resize(column.Data.size() + column.ElementSize);
        }

        m_Entities.push_back(entity);
        return GetEntitiesSize() - 1;
    }

    Entity Archetype::RemoveRow(uint32_t row)
    {
        assert(row < GetEntitiesSize());

        const uint32_t lastRow = GetEntitiesSize() - 1;
        Entity movedEntity = NullEntity;

        if (row != lastRow)
        {
            // Swap-remove: move last element into row for deleting
            for (Column& column : m_Columns)
            {
                std::memcpy(column.Data.data() + row * column.ElementSize,
                            column.Data.data() + lastRow * column.ElementSize,
                            column.ElementSize);
            }

            m_Entities[row] = m_Entities[lastRow];
            movedEntity = m_Entities[row];
        }

        for (Column& column : m_Columns)
        {
            column.Data.resize(column.Data.size() - column.ElementSize);
        }
        m_Entities.pop_back();

        return movedEntity;
    }

    void* Archetype::GetComponent(ComponentTypeId type, uint32_t row)
    {
        int index = FindColumn(type);
        assert(index != INDEX_NONE && row < GetEntitiesSize());

        Column& column = m_Columns[index];
        return column.Data.data() + row * column.ElementSize;
    }

    void* Archetype::GetColumnData(ComponentTypeId type)
    {
        int index = FindColumn(type);
        assert(index != INDEX_NONE);
        
        return m_Columns[index].Data.data();
    }

    int Archetype::FindColumn(ComponentTypeId type) const
    {
        for (int i = 0; i < static_cast<int>(m_Signature.size()); i++)
        {
            if (m_Signature[i] == type)
            {
                return i;
            }
        }
        return INDEX_NONE;
    }
}
