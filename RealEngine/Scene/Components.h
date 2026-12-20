#pragma once

#include <glm/glm.hpp>

#include "Renderer/Core/Transform.h"

class Mesh;
class Material;

struct MeshRenderer
{
    Mesh* MeshPtr = nullptr;
    Material* MaterialPtr = nullptr;

    // 0..1, blends the instance to white, for hit feedback
    float Flash = 0.0f;
};

struct Velocity
{
    glm::vec3 Value = glm::vec3(0.0f);
};
