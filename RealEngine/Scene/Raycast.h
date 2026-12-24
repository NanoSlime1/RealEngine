#pragma once

#include <memory>
#include <glm/glm.hpp>

#include "Renderer/Core/Mesh.h"

class GameObject;

bool RayIntersectsAABB(const glm::vec3& origin, const glm::vec3& direction, const AABB& box, float& outDistance);

// Nearest object hit, outHit and closest stay unchanged on a miss
void Raycast(const std::shared_ptr<GameObject>& object, const glm::mat4& parentMatrix,
                const glm::vec3& origin, 
                const glm::vec3& direction,
                std::shared_ptr<GameObject>& outHit, 
                float& closest);
