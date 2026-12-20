#include "SpatialGrid.h"
#include <cmath>

SpatialGrid::SpatialGrid(float cellSize)
    :m_CellSize(cellSize)
{
}

void SpatialGrid::Clear()
{
    // Empty the cells but keep them, so the next rebuild reuses their memory instead of allocating thousands of vectors
    for (auto& [key, indices] : m_Cells)
    {
        indices.clear();
    }
}

void SpatialGrid::Insert(int index, const glm::vec3& position)
{
    int cellX = static_cast<int>(std::floor(position.x / m_CellSize));
    int cellZ = static_cast<int>(std::floor(position.z / m_CellSize));
    
    m_Cells[GetCellKey(cellX, cellZ)].push_back(index);
}

void SpatialGrid::QueryNeighbors(const glm::vec3& position, std::vector<int>& outIndices) const
{
    outIndices.clear();
    
    int cellX = static_cast<int>(std::floor(position.x / m_CellSize));
    int cellZ = static_cast<int>(std::floor(position.z / m_CellSize));
    
    // Own cell and the 8 around it
    for (int dx = -1; dx <= 1; ++dx)
    {
        for (int dz = -1; dz <= 1; ++dz)
        {
            // find instead of [] so empty cells aren't created
            auto it = m_Cells.find(GetCellKey(cellX + dx, cellZ + dz));
            if (it != m_Cells.end())
            {
                outIndices.insert(outIndices.end(), it->second.begin(), it->second.end());
            }
        }
    }
}

int64_t SpatialGrid::GetCellKey(int cellX, int cellZ) const
{
    // X in the high 32 bits, Z in the low 32. Z goes through uint32_t so a negative value doesn't overwrite X
    return (static_cast<int64_t>(cellX) << 32) | static_cast<uint32_t>(cellZ);
}
