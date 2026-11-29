#pragma once

#include <unordered_map>
#include <vector>
#include <cstdint>
#include "glm/vec3.hpp"


class SpatialGrid
{
public:
    SpatialGrid(float cellSize);
    
    void Clear();
    void Insert(int index, const glm::vec3& position);
    void QueryNeighbors(const glm::vec3& position, std::vector<int>& outIndices) const;

private:
    int64_t GetCellKey(int cellX, int cellZ) const;

    float m_CellSize;
    std::unordered_map<int64_t, std::vector<int>> m_Cells;
};
