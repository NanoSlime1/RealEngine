#pragma once

#include <glm/glm.hpp>

#include "Core/Camera.h"

// Camera above the player at a fixed pitch, wheel to zoom, hold RMB to turn
class TopDownCameraController
{
public:
    TopDownCameraController();

    void Update(const glm::vec3& target, float deltaTime, bool canControl);
    void SnapTo(const glm::vec3& target);

    // 0..1, adds up and fades by itself. For single hits
    void AddShake(float amount);
    // For damage that goes on every frame: holds the shake at this level while it lasts
    void KeepShakeAtLeast(float amount);

    Camera& GetCamera() { return m_Camera; }

    void DrawDebugUI();

    float Yaw = -90.0f;
    float Pitch = -40.0f;

    float ZoomStep = 2.0f;
    
    float RotateSpeed = 0.25f;
    float MinDistance = 8.0f;
    float MaxDistance = 30.0f;
    float FollowSpeed = 8.0f;

    float MaxShakeOffset = 0.4f;
    float ShakeFadeSpeed = 1.5f;
    float ShakeFrequency = 25.0f;

private:
    void UpdateCameraTransform();

    Camera m_Camera;
    float m_Distance = 16.0f;
    glm::vec3 m_Target = glm::vec3(0.0f);

    float m_Shake = 0.0f;
    float m_ShakeTime = 0.0f;
};
