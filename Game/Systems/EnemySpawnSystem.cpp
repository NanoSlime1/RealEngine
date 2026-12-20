#include "EnemySpawnSystem.h"

#include <cmath>
#include <glm/gtc/constants.hpp>

#include "Core/Profiler.h"
#include "ECS/EntityManager.h"
#include "GameComponents.h"
#include "Scene/Components.h"
#include "UnitType.h"

void EnemySpawnSystem::Update(ECS::EntityManager& entityManager, const std::vector<const UnitType*>& types,
                              const glm::vec3& center, int aliveEnemies, float deltaTime)
{
    PROFILE_SCOPE("Enemy Spawn");

    m_ElapsedTime += deltaTime;
    m_SpawnAccumulator += GetSpawnCurrentRate() * deltaTime;

    // Timer
    while (m_SpawnAccumulator >= 1.0f)
    {
        m_SpawnAccumulator -= 1.0f;

        if (aliveEnemies >= MaxEnemies)
        {
            continue;
        }

        SpawnOneEntity(entityManager, PickType(types), center);
        ++aliveEnemies;
    }
}

void EnemySpawnSystem::SpawnMany(ECS::EntityManager& entityManager, const std::vector<const UnitType*>& types,
                                 const glm::vec3& center, int count)
{
    if (types.empty())
    {
        return;
    }

    for (int i = 0; i < count; ++i)
    {
        SpawnOneEntity(entityManager, PickType(types), center);
    }
}

float EnemySpawnSystem::GetSpawnCurrentRate() const
{
    return glm::min(StartRate + RateGrowth * m_ElapsedTime, MaxRate);
}

float EnemySpawnSystem::GetCurrentHealth() const
{
    return StartHealth + HealthGrowth * m_ElapsedTime;
}

const UnitType& EnemySpawnSystem::PickType(const std::vector<const UnitType*>& types)
{
    // Random by weights
    std::vector<float> weights;
    for (const UnitType* type : types)
    {
        weights.push_back(type->SpawnWeight);
    }

    std::discrete_distribution<int> distribution(weights.begin(), weights.end());
    return *types[distribution(m_Random)];
}

void EnemySpawnSystem::SpawnOneEntity(ECS::EntityManager& entityManager, const UnitType& type, const glm::vec3& center)
{
    std::uniform_real_distribution<float> angleDistribution(0.0f, glm::two_pi<float>());
    std::uniform_real_distribution<float> jitterDistribution(-SpawnRadiusJitter, SpawnRadiusJitter);

    float angle = angleDistribution(m_Random);
    float radius = SpawnRadius + jitterDistribution(m_Random);

    Transform transform;
    transform.Position = center + glm::vec3(std::cos(angle) * radius, 0.0f, std::sin(angle) * radius);
    transform.Scale = glm::vec3(type.Scale);

    ECS::Entity enemy = entityManager.CreateEntity();
    entityManager.AddComponent<Transform>(enemy, transform);
    entityManager.AddComponent<MeshRenderer>(enemy, { type.MeshAsset.get(), type.MaterialAsset.get() });
    entityManager.AddComponent<Velocity>(enemy, { glm::vec3(0.0f) });
    float health = GetCurrentHealth() * type.HealthMultiplier;
    entityManager.AddComponent<Enemy>(enemy, { enemy, health, health, type.Speed });
}
