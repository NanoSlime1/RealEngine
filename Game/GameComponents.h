#pragma once

#include <glm/glm.hpp>

#include "ECS/Entity.h"

// Zombies in the crowd
struct Enemy
{
    ECS::Entity Self;
};

// Own velocity, so the crowd system doesn't move bullets
struct Projectile
{
    glm::vec3 Velocity = glm::vec3(0.0f);
    float Lifetime = 0.0f;
    
    ECS::Entity Self;
};
