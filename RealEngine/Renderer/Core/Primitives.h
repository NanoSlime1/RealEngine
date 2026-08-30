#pragma once

#include <memory>
#include <glm/glm.hpp>

class Mesh;

namespace Primitives
{
    std::shared_ptr<Mesh> CreateSphere(int segments = 16, int rings = 12);
    
    std::shared_ptr<Mesh> CreatePlane(float size, const glm::vec3& color);
}
