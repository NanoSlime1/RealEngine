#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Transform
{
    glm::vec3 Position = glm::vec3(0.0f);
    glm::vec3 Rotation = glm::vec3(0.0f); // Pitch, Yaw, Roll in degrees
    glm::vec3 Scale    = glm::vec3(1.0f);

    // Calculates and returns the final Model matrix based on Position, Rotation, and Scale
    glm::mat4 GetModelMatrix() const
    {
        glm::mat4 model = glm::mat4(1.0f);

        // 1. Translation
        model = glm::translate(model, Position);

        // 2. Rotation around X, Y, and Z axes
        model = glm::rotate(model, glm::radians(Rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::rotate(model, glm::radians(Rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, glm::radians(Rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));

        // 3. Scaling
        model = glm::scale(model, Scale);

        return model;
    }
};