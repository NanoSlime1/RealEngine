#include "ExperienceSystem.h"

#include "ECS/EntityManager.h"
#include "GameComponents.h"
#include "Scene/Components.h"
#include "UnitType.h"

void ExperienceSystem::SpawnGems(ECS::EntityManager& entityManager, const UnitType& type, const std::vector<glm::vec3>& positions)
{
    for (const glm::vec3& position : positions)
    {
        ECS::Entity gem = entityManager.CreateEntity();

        Transform transform;
        transform.Position = position + glm::vec3(0.0f, GemHeight, 0.0f);
        transform.Scale = glm::vec3(GemScale);

        entityManager.AddComponent<Transform>(gem, transform);
        entityManager.AddComponent<MeshRenderer>(gem, { type.MeshAsset.get(), type.MaterialAsset.get() });
        entityManager.AddComponent<ExperienceGem>(gem, { GemValue, gem });
    }
}

float ExperienceSystem::Update(ECS::EntityManager& entityManager, const glm::vec3& playerPosition, float deltaTime)
{
    m_ToDestroy.clear();
    float collected = 0.0f;

    entityManager.ForEach<Transform, ExperienceGem>([&](Transform& transform, ExperienceGem& gem)
    {
        glm::vec3 toPlayer = playerPosition - transform.Position;
        toPlayer.y = 0.0f;
        float distance = glm::length(toPlayer);

        if (distance < PickupRadius)
        {
            collected += gem.Value;
            m_ToDestroy.push_back(gem.Self);
        }
        else if (distance < MagnetRadius)
        {
            transform.Position += (toPlayer / distance) * MagnetSpeed * deltaTime;
        }
    });

    for (ECS::Entity entity : m_ToDestroy)
    {
        entityManager.DestroyEntity(entity);
    }

    return collected;
}
