#pragma once

#include <memory>

#include "Renderer/Core/Material.h"
#include "Renderer/Core/Mesh.h"

enum class UnitTypeId
{
    Zombie,
    Alien,
    Robot,
    Bullet,
    ExperienceGem,
    BigExperienceGem,
    HealthPickup,
    MagnetPickup,
    Count
};

struct UnitType
{
    std::shared_ptr<Mesh> MeshAsset;
    std::shared_ptr<Material> MaterialAsset;
    float Speed = 1.0f;

    float HealthMultiplier = 1.0f;
    float SpawnWeight = 1.0f;
    float Scale = 1.0f;
};
