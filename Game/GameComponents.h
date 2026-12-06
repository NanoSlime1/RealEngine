#pragma once

#include <glm/glm.hpp>

#include "ECS/Entity.h"

struct Enemy
{
    ECS::Entity Self;
    float Health = 0.0f;
    float MaxHealth = 0.0f;
    float Speed = 0.0f;
};

struct Projectile
{
    glm::vec3 Velocity = glm::vec3(0.0f);
    float Lifetime = 0.0f;
    
    ECS::Entity Self;
};

enum class PickupKind
{
    Experience,
    Health,
    Magnet
};

struct Pickup
{
    PickupKind Kind = PickupKind::Experience;
    
    float Value = 0.0f;
    
    bool IsPulled = false;
    ECS::Entity Self;
};
