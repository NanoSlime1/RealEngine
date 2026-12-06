#include "PickupSystem.h"

#include "ECS/EntityManager.h"
#include "Scene/Components.h"
#include "UnitType.h"

void PickupSystem::SetTypes(const UnitType* gem, const UnitType* bigGem, const UnitType* heal, const UnitType* magnet)
{
    m_GemType = gem;
    m_BigGemType = bigGem;
    m_HealType = heal;
    m_MagnetType = magnet;
}

void PickupSystem::SpawnDrops(ECS::EntityManager& entityManager, const std::vector<glm::vec3>& positions)
{
    std::uniform_real_distribution<float> roll(0.0f, 1.0f);

    for (const glm::vec3& position : positions)
    {
        float value = roll(m_Random);

        if (value < MagnetChance)
        {
            Spawn(entityManager, *m_MagnetType, position, PickupKind::Magnet, 0.0f);
        }
        else if (value < MagnetChance + HealChance)
        {
            Spawn(entityManager, *m_HealType, position, PickupKind::Health, HealAmount);
        }
        else if (value < MagnetChance + HealChance + BigGemChance)
        {
            Spawn(entityManager, *m_BigGemType, position, PickupKind::Experience, BigGemValue);
        }
        else
        {
            Spawn(entityManager, *m_GemType, position, PickupKind::Experience, GemValue);
        }
    }
}

void PickupSystem::Spawn(ECS::EntityManager& entityManager, const UnitType& type, const glm::vec3& position, PickupKind kind, float value)
{
    ECS::Entity entity = entityManager.CreateEntity();

    Transform transform;
    transform.Position = position + glm::vec3(0.0f, DropHeight, 0.0f);
    transform.Scale = glm::vec3(type.Scale);

    Pickup pickup;
    pickup.Kind = kind;
    pickup.Value = value;
    pickup.Self = entity;

    entityManager.AddComponent<Transform>(entity, transform);
    entityManager.AddComponent<MeshRenderer>(entity, { type.MeshAsset.get(), type.MaterialAsset.get() });
    entityManager.AddComponent<Pickup>(entity, pickup);
}

PickupResult PickupSystem::Update(ECS::EntityManager& entityManager, const glm::vec3& playerPosition, float deltaTime)
{
    m_ToDestroy.clear();
    PickupResult result;
    bool magnetPicked = false;

    entityManager.ForEach<Transform, Pickup>([&](Transform& transform, Pickup& pickup)
    {
        glm::vec3 toPlayer = playerPosition - transform.Position;
        toPlayer.y = 0.0f;
        float distance = glm::length(toPlayer);

        if (distance < PickupRadius)
        {
            switch (pickup.Kind)
            {
            case PickupKind::Experience: result.Experience += pickup.Value; break;
            case PickupKind::Health: result.Healing += pickup.Value; break;
            case PickupKind::Magnet: magnetPicked = true; break;
            }

            m_ToDestroy.push_back(pickup.Self);
        }
        else if (pickup.IsPulled)
        {
            transform.Position += (toPlayer / distance) * PulledSpeed * deltaTime;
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

    if (magnetPicked)
    {
        entityManager.ForEach<Pickup>([](Pickup& pickup)
        {
            if (pickup.Kind == PickupKind::Experience)
            {
                pickup.IsPulled = true;
            }
        });
    }

    return result;
}
