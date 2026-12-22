#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/euler_angles.hpp>

struct Transform
{
    glm::vec3 Position = glm::vec3(0.0f);
    glm::vec3 Rotation = glm::vec3(0.0f); // Pitch, Yaw, Roll in degrees
    glm::vec3 Scale    = glm::vec3(1.0f);

    // Calculates and returns the final Model matrix based on Position, Rotation, and Scale
    glm::mat4 GetModelMatrix() const
    {
        // Same result as translate * rotateX * rotateY * rotateZ * scale, without the matrix multiplications
        glm::mat4 model = glm::eulerAngleXYZ(glm::radians(Rotation.x), glm::radians(Rotation.y), glm::radians(Rotation.z));
        model[0] *= Scale.x;
        model[1] *= Scale.y;
        model[2] *= Scale.z;
        model[3] = glm::vec4(Position, 1.0f);
        return model;
    }
};