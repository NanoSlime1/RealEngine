#pragma once

#include <glm/glm.hpp>

#include "Renderer/Core/Transform.h"

class Mesh;
class Material;

struct MeshRenderer
{
    Mesh* MeshPtr = nullptr;
    Material* MaterialPtr = nullptr;
};

struct Velocity
{
    glm::vec3 Value = glm::vec3(0.0f);
};
