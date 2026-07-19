#pragma once

#include <glm/glm.hpp>

// Light that comes from one direction everywhere in the scene, like the sun
struct DirectionalLight
{
    glm::vec3 Direction = glm::normalize(glm::vec3(-0.5f, -1.0f, -0.3f));
    glm::vec3 Color = glm::vec3(1.0f);
    float Intensity = 1.0f;
};
