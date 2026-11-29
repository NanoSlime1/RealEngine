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

    float Lifetime = 2.0f;
    float Scale = 0.12f;
    float HitRadius = 0.45f;

private:
    std::vector<ECS::Entity> m_ToDestroy;
    std::vector<int> m_Neighbors;
};
