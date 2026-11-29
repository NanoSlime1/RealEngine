#pragma once

#include <glm/glm.hpp>

#include "Core/Camera.h"

// Camera above the player at a fixed angle, use wheel to zoom
class TopDownCameraController
{
public:
    TopDownCameraController();

    void Update(const glm::vec3& target, float deltaTime, bool canControl);
    void SnapTo(const glm::vec3& target);

    Camera& GetCamera() { return m_Camera; }

    void DrawDebugUI();

    float Yaw = -90.0f;
    float Pitch = -40.0f;

    float ZoomStep = 2.0f;
    float MinDistance = 8.0f;
    float MaxDistance = 30.0f;
    float FollowSpeed = 8.0f;

private:
    void UpdateCameraTransform();

    Camera m_Camera;
    float m_Distance = 16.0f;
    glm::vec3 m_Target = glm::vec3(0.0f);
};
