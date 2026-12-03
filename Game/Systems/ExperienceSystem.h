#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "ECS/Entity.h"

namespace ECS
{
    class EntityManager;
}

struct UnitType;

// Drops gems where enemies die, pulls close ones to the player and collects them
class ExperienceSystem
{
public:
    void SpawnGems(ECS::EntityManager& entityManager, const UnitType& type, const std::vector<glm::vec3>& positions);

    // Returns the experience collected this frame
    float Update(ECS::EntityManager& entityManager, const glm::vec3& playerPosition, float deltaTime);

    float GemValue = 1.0f;
    float GemScale = 0.075f;
    // Above the floor, so the gem is not half inside it
    float GemHeight = 0.15f;

    float MagnetRadius = 3.0f;
    float MagnetSpeed = 12.0f;
    float PickupRadius = 0.6f;

private:
    std::vector<ECS::Entity> m_ToDestroy;
};
