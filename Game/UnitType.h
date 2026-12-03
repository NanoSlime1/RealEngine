#pragma once

#include <memory>

#include "Renderer/Core/Material.h"
#include "Renderer/Core/Mesh.h"

enum class UnitTypeId
{
    Zombie,
    Bullet,
    ExperienceGem,
    Count
};

struct UnitType
{
    std::shared_ptr<Mesh> MeshAsset;
    std::shared_ptr<Material> MaterialAsset;
    float Speed = 1.0f;
};
