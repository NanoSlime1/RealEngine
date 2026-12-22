#include "PickupSystem.h"

#include "Core/Profiler.h"
#include "ECS/EntityManager.h"
#include "Scene/Components.h"
#include "UnitType.h"

void PickupSystem::SetTypes(const UnitType* gem, const UnitType* bigGem, const UnitType* heal, const UnitType* magnet)
{
    m_DropTable.clear();
    m_DropTable.push_back({ magnet, PickupKind::Magnet, 0.0f, MagnetChance });
    m_DropTable.push_back({ heal, PickupKind::Health, HealAmount, HealChance });
    m_DropTable.push_back({ bigGem, PickupKind::Experience, BigGemValue, BigGemChance });
    m_DropTable.push_back({ gem, PickupKind::Experience, GemValue, 1.0f - MagnetChance - HealChance - BigGemChance });
}

void PickupSystem::SpawnDrops(ECS::EntityManager& entityManager, const std::vector<glm::vec3>& positions)
{
    std::vector<float> weights;
    for (const DropEntry& drop : m_DropTable)
    {
        weights.push_back(drop.Weight);
    }

    std::discrete_distribution<int> roll(weights.begin(), weights.end());
    
    for (const glm::vec3& position : positions)
    {
        const DropEntry& drop = m_DropTable[roll(m_Random)];
        
        Spawn(entityManager, *drop.Type, position, drop.Kind, drop.Value);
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
    PROFILE_SCOPE("Pickups");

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
            result.Any = true;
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
