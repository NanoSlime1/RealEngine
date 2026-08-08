#pragma once

#include <glm/glm.hpp>

// Light that shines in all directions from one point, like a light bulb
struct PointLight
{
    glm::vec3 Position = glm::vec3(1.5f, 1.0f, 2.0f);
    glm::vec3 Color = glm::vec3(1.0f, 0.6f, 0.3f);
    float Intensity = 2.0f;

    // Distance at which the light fades out completely
    float Radius = 4.0f;
};
