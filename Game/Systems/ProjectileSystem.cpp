#include "ProjectileSystem.h"

#include "Core/Profiler.h"
#include "ECS/EntityManager.h"
#include "GameComponents.h"
#include "Scene/Components.h"
#include "UnitType.h"
#include "Systems/CrowdMovementSystem.h"

void ProjectileSystem::Spawn(ECS::EntityManager& entityManager, const UnitType& type,
                             const glm::vec3& position, const glm::vec3& direction)
{
    ECS::Entity bullet = entityManager.CreateEntity();

    Transform transform;
    transform.Position = position;
    transform.Scale = glm::vec3(Scale);

    Projectile projectile;
    projectile.Velocity = glm::normalize(direction) * type.Speed;
    projectile.Lifetime = Lifetime;
    projectile.Self = bullet;

    entityManager.AddComponent<Transform>(bullet, transform);
    entityManager.AddComponent<MeshRenderer>(bullet, { type.MeshAsset.get(), type.MaterialAsset.get() });
    entityManager.AddComponent<Projectile>(bullet, projectile);
}

void ProjectileSystem::Update(ECS::EntityManager& entityManager, const CrowdMovementSystem& crowd, float deltaTime)
{
    PROFILE_SCOPE("Projectiles");

    m_ToDestroy.clear();
    m_HitEnemies.clear();
    m_HitPositions.clear();
    m_DeathPositions.clear();
    m_HasHits = false;

    entityManager.ForEach<Transform, Projectile>([&](Transform& transform, Projectile& projectile)
    {
        transform.Position += projectile.Velocity * deltaTime;

        projectile.Lifetime -= deltaTime;
        if (projectile.Lifetime <= 0.0f)
        {
            m_ToDestroy.push_back(projectile.Self);
            return;
        }

        // Check only enemies near the bullet
        const std::vector<glm::vec3>& enemyPositions = crowd.GetPositions();
        crowd.GetGrid().QueryNeighbors(transform.Position, m_Neighbors);

        for (int i : m_Neighbors)
        {
            glm::vec3 offset = transform.Position - enemyPositions[i];
            offset.y = 0.0f;

            if (glm::length(offset) >= HitRadius)
            {
                continue;
            }

            ECS::Entity enemyEntity = crowd.GetEntities()[i];
            Enemy& enemy = entityManager.GetComponent<Enemy>(enemyEntity);

            // Already killed by another bullet this frame, let this one fly on
            if (enemy.Health <= 0.0f)
            {
                continue;
            }

            enemy.Health -= Damage;
            m_HasHits = true;
            entityManager.GetComponent<MeshRenderer>(enemyEntity).Flash = 1.0f;
            if (enemy.Health <= 0.0f)
            {
                m_HitEnemies.push_back(enemyEntity);
                m_HitPositions.push_back(enemyPositions[i]);
            }

            m_ToDestroy.push_back(projectile.Self);
            break;
        }
    });

    for (size_t i = 0; i < m_HitEnemies.size(); ++i)
    {
        if (entityManager.IsAlive(m_HitEnemies[i]))
        {
            entityManager.DestroyEntity(m_HitEnemies[i]);
            m_DeathPositions.push_back(m_HitPositions[i]);
            ++m_KillCount;
        }
    }

    for (ECS::Entity entity : m_ToDestroy)
    {
        if (entityManager.IsAlive(entity))
        {
            entityManager.DestroyEntity(entity);
        }
    }
}
