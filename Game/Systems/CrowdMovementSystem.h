#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "ECS/Entity.h"
#include "SpatialGrid.h"

namespace ECS
{
    class EntityManager;
}

// Enemies chase the player and push each other apart
class CrowdMovementSystem
{
public:
    void Update(ECS::EntityManager& entityManager, const glm::vec3& playerPosition, float deltaTime);

    const SpatialGrid& GetGrid() const { return m_Grid; }
    const std::vector<glm::vec3>& GetPositions() const { return m_Positions; }
    // Same order as the grid and GetPositions
    const std::vector<ECS::Entity>& GetEntities() const { return m_Entities; }
    
    // Settings
    float EnemySpeed = 2.0f;
    float SeparationRadius = 0.9f;
    float SeparationStrength = 0.5f;
    float StopDistance = 1.0f;
    float MinDistance = 0.7f;

private:
    void RebuildGrid(ECS::EntityManager& entityManager);
    void UpdateVelocities(ECS::EntityManager& entityManager, const glm::vec3& playerPosition, float deltaTime);
    void ApplyVelocities(ECS::EntityManager& entityManager, float deltaTime);
    void ResolveOverlaps(ECS::EntityManager& entityManager);

    SpatialGrid m_Grid{ 1.0f };
    std::vector<glm::vec3> m_Positions;
    std::vector<ECS::Entity> m_Entities;
    std::vector<int> m_Neighbors;
};
