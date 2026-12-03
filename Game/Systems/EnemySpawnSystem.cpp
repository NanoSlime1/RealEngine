#include "EnemySpawnSystem.h"

#include <cmath>
#include <glm/gtc/constants.hpp>

#include "ECS/EntityManager.h"
#include "GameComponents.h"
#include "Scene/Components.h"
#include "UnitType.h"

void EnemySpawnSystem::Update(ECS::EntityManager& entityManager, const UnitType& type,
                              const glm::vec3& center, int aliveEnemies, float deltaTime)
{
    m_ElapsedTime += deltaTime;
    m_SpawnAccumulator += GetCurrentRate() * deltaTime;

    while (m_SpawnAccumulator >= 1.0f)
    {
        m_SpawnAccumulator -= 1.0f;

        if (aliveEnemies >= MaxEnemies)
        {
            continue;
        }

        SpawnOne(entityManager, type, center);
        ++aliveEnemies;
    }
}

float EnemySpawnSystem::GetCurrentRate() const
{
    return glm::min(StartRate + RateGrowth * m_ElapsedTime, MaxRate);
}

float EnemySpawnSystem::GetCurrentHealth() const
{
    return StartHealth + HealthGrowth * m_ElapsedTime;
}

void EnemySpawnSystem::SpawnOne(ECS::EntityManager& entityManager, const UnitType& type, const glm::vec3& center)
{
    std::uniform_real_distribution<float> angleDistribution(0.0f, glm::two_pi<float>());
    std::uniform_real_distribution<float> jitterDistribution(-SpawnRadiusJitter, SpawnRadiusJitter);

    float angle = angleDistribution(m_Random);
    float radius = SpawnRadius + jitterDistribution(m_Random);

    Transform transform;
    transform.Position = center + glm::vec3(std::cos(angle) * radius, 0.0f, std::sin(angle) * radius);

    ECS::Entity enemy = entityManager.CreateEntity();
    entityManager.AddComponent<Transform>(enemy, transform);
    entityManager.AddComponent<MeshRenderer>(enemy, { type.MeshAsset.get(), type.MaterialAsset.get() });
    entityManager.AddComponent<Velocity>(enemy, { glm::vec3(0.0f) });
    float health = GetCurrentHealth();
    entityManager.AddComponent<Enemy>(enemy, { enemy, health, health });
}
