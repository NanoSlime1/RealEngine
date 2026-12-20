#pragma once

#include <random>
#include <vector>
#include <glm/glm.hpp>

namespace ECS
{
    class EntityManager;
}

struct UnitType;

// Spawns enemies around the player, faster over time
class EnemySpawnSystem
{
public:
    void Update(ECS::EntityManager& entityManager, const std::vector<const UnitType*>& types,
                const glm::vec3& center, int aliveEnemies, float deltaTime);

    float GetSpawnCurrentRate() const;
    float GetCurrentHealth() const;
    float GetElapsedTime() const { return m_ElapsedTime; }
    void Reset() { m_ElapsedTime = 0.0f; m_SpawnAccumulator = 0.0f; }

    // For stress tests, ignores MaxEnemies
    void SpawnMany(ECS::EntityManager& entityManager, const std::vector<const UnitType*>& types,
                   const glm::vec3& center, int count);

    // Enemies per second and Grow speed
    float StartRate = 2.0f;
    float RateGrowth = 0.1f;
    float MaxRate = 60.0f;

    // Health at the start and how much it grows every second
    float StartHealth = 20.0f;
    float HealthGrowth = 0.5f;

    // Off screen
    float SpawnRadius = 20.0f;
    float SpawnRadiusJitter = 3.0f;

    // Limit for performance
    int MaxEnemies = 1500;

private:
    void SpawnOneEntity(ECS::EntityManager& entityManager, const UnitType& type, const glm::vec3& center);
    const UnitType& PickType(const std::vector<const UnitType*>& types);

    float m_ElapsedTime = 0.0f;
    float m_SpawnAccumulator = 0.0f;
    std::mt19937 m_Random{ std::random_device{}() };
};
