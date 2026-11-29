#pragma once

#include "Scene/GameObject.h"

class Camera;

class Player : public GameObject
{
public:
    Player();

    void Update(float deltaTime) override;

    // WASD moves relative to this camera
    void SetCamera(const Camera* camera) { m_Camera = camera; }
    void SetInputEnabled(bool enabled) { m_IsInputEnabled = enabled; }
    void SetAimTarget(const glm::vec3& target) { m_AimTarget = target; }

private:
    void HandleMovement(float deltaTime);
    void HandleRotation(float deltaTime);

    float m_MovementSpeed = 10.0f;
    
    // Degrees per second
    float m_TurnSpeed = 720.0f;
    glm::vec3 m_AimTarget = glm::vec3(0.0f);

    const Camera* m_Camera = nullptr;
    bool m_IsInputEnabled = true;
};
