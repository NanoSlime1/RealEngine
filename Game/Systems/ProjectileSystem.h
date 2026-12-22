#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "ECS/Entity.h"

namespace ECS
{
    class EntityManager;
}

struct UnitType;
class CrowdMovementSystem;

class ProjectileSystem
{
public:
    void Spawn(ECS::EntityManager& entityManager, const UnitType& type,
               const glm::vec3& position, const glm::vec3& direction);
    void Update(ECS::EntityManager& entityManager, const CrowdMovementSystem& crowd, float deltaTime);

    bool HasHits() const { return m_HasHits; }
    int GetKillCount() const { return m_KillCount; }
    void ResetKillCount() { m_KillCount = 0; }

    // Death of the enemy drop ex gems
    const std::vector<glm::vec3>& GetDeathPositions() const { return m_DeathPositions; }

    float Lifetime = 2.0f;
    float Scale = 0.12f;
    float Damage = 10.0f;
    float HitRadius = 0.45f;

private:
    std::vector<ECS::Entity> m_ToDestroy;
    std::vector<ECS::Entity> m_HitEnemies;
    std::vector<glm::vec3> m_HitPositions;
    std::vector<glm::vec3> m_DeathPositions;
    int m_KillCount = 0;
    bool m_HasHits = false;
    std::vector<int> m_Neighbors;
};
