#pragma once

#include <random>
#include <vector>
#include <glm/glm.hpp>

#include "ECS/Entity.h"
#include "GameComponents.h"

namespace ECS
{
    class EntityManager;
}

struct UnitType;

struct PickupResult
{
    float Experience = 0.0f;
    float Healing = 0.0f;
    bool Any = false;
};

class PickupSystem
{
public:
    void SetTypes(const UnitType* gem, const UnitType* bigGem, const UnitType* heal, const UnitType* magnet);

    void SpawnDrops(ECS::EntityManager& entityManager, const std::vector<glm::vec3>& positions);
    PickupResult Update(ECS::EntityManager& entityManager, const glm::vec3& playerPosition, float deltaTime);

    float GemValue = 1.0f;
    float BigGemValue = 5.0f;
    float HealAmount = 25.0f;

    float BigGemChance = 0.05f;
    float HealChance = 0.02f;
    float MagnetChance = 0.005f;
    
    float DropHeight = 0.15f;

    float MagnetRadius = 3.0f;
    float MagnetSpeed = 12.0f;
    
    float PulledSpeed = 25.0f;
    float PickupRadius = 0.6f;

private:
    void Spawn(ECS::EntityManager& entityManager, const UnitType& type, const glm::vec3& position, PickupKind kind, float value);

    std::vector<ECS::Entity> m_ToDestroy;
    std::mt19937 m_Random{ std::random_device{}() };
    
    struct DropEntry
    {
        const UnitType* Type;
        PickupKind Kind;
        float Value;
        float Weight;
    };
    std::vector<DropEntry> m_DropTable;
};
