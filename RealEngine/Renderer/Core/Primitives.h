#pragma once

#include <memory>
#include <glm/glm.hpp>

class Mesh;

namespace Primitives
{
    std::shared_ptr<Mesh> CreateSphere(int segments = 16, int rings = 12);
    
    // uvRepeat tiles the texture across the plane
    std::shared_ptr<Mesh> CreatePlane(float size, const glm::vec3& color, float uvRepeat = 1.0f);
}
