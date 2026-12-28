#include "TopDownCameraController.h"

#include <cmath>
#include <GLFW/glfw3.h>
#include <imgui.h>

#include "Core/InputSystem.h"

TopDownCameraController::TopDownCameraController()
{
    UpdateCameraTransform();
}

void TopDownCameraController::Update(const glm::vec3& target, float deltaTime, bool canControl)
{
    float scroll = InputSystem::GetScrollOffset();
    if (canControl && scroll != 0.0f && !ImGui::GetIO().WantCaptureMouse)
    {
        m_Distance = glm::clamp(m_Distance - scroll * ZoomStep, MinDistance, MaxDistance);
    }

    if (canControl && InputSystem::IsMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT) && !ImGui::GetIO().WantCaptureMouse)
    {
        // Wrapped to -180..180, the range of the debug slider
        Yaw = std::remainder(Yaw + InputSystem::GetMouseOffsetX() * RotateSpeed, 360.0f);
    }

    // Smooth follow
    float blend = glm::min(1.0f, FollowSpeed * deltaTime);
    m_Target = glm::mix(m_Target, target, blend);

    UpdateCameraTransform();

    m_ShakeTime += deltaTime;
    m_Shake = glm::max(m_Shake - ShakeFadeSpeed * deltaTime, 0.0f);

    // Squared, so small hits barely move the camera and big ones clearly do.
    // Sines with different speeds give a smooth wobble instead of random jumps
    float strength = m_Shake * m_Shake * MaxShakeOffset;
    float offsetX = std::sin(m_ShakeTime * ShakeFrequency) * std::sin(m_ShakeTime * ShakeFrequency * 0.37f + 1.3f);
    float offsetY = std::sin(m_ShakeTime * ShakeFrequency * 1.13f + 2.1f) * std::sin(m_ShakeTime * ShakeFrequency * 0.53f);
    m_Camera.Position += (m_Camera.Right * offsetX + m_Camera.Up * offsetY) * strength;
}

void TopDownCameraController::AddShake(float amount)
{
    m_Shake = glm::min(m_Shake + amount, 1.0f);
}

void TopDownCameraController::KeepShakeAtLeast(float amount)
{
    m_Shake = glm::max(m_Shake, glm::min(amount, 1.0f));
}

void TopDownCameraController::SnapTo(const glm::vec3& target)
{
    m_Target = target;
    UpdateCameraTransform();
}

void TopDownCameraController::DrawDebugUI()
{
    ImGui::Begin("Camera");

    ImGui::SliderFloat("Pitch", &Pitch, -89.0f, -10.0f, "%.0f deg");
    ImGui::SliderFloat("Yaw", &Yaw, -180.0f, 180.0f, "%.0f deg");
    ImGui::SliderFloat("Distance", &m_Distance, MinDistance, MaxDistance);
    ImGui::SliderFloat("Follow speed", &FollowSpeed, 1.0f, 20.0f);
    ImGui::SliderFloat("Field of view", &m_Camera.Fov, 20.0f, 90.0f, "%.0f deg");

    ImGui::SeparatorText("Shake");
    ImGui::SliderFloat("Max offset", &MaxShakeOffset, 0.0f, 2.0f);
    ImGui::SliderFloat("Fade speed", &ShakeFadeSpeed, 0.1f, 5.0f);
    ImGui::SliderFloat("Frequency", &ShakeFrequency, 1.0f, 60.0f);
    if (ImGui::Button("Test shake"))
    {
        AddShake(0.8f);
    }

    if (ImGui::Button("Reset"))
    {
        Yaw = -90.0f;
        Pitch = -40.0f;
        m_Distance = 16.0f;
        FollowSpeed = 8.0f;
        m_Camera.Fov = 45.0f;
    }

    ImGui::End();
}

void TopDownCameraController::UpdateCameraTransform()
{
    m_Camera.SetRotation(Yaw, Pitch);

    // Move back from the target
    m_Camera.Position = m_Target - m_Camera.Front * m_Distance;
}
