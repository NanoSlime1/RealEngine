#include "Player.h"
#include "Core/Camera.h"
#include "Core/InputSystem.h"

#include <cmath>

Player::Player()
    : GameObject("Player")
{
}

void Player::ResetStats()
{
    m_MaxHealth = 100.0f;
    m_Health = m_MaxHealth;
    m_MovementSpeed = 5.0f;
}

void Player::Update(float deltaTime)
{
    HandleMovement(deltaTime);
    HandleRotation(deltaTime);

    GameObject::Update(deltaTime);
}

void Player::HandleRotation(float deltaTime)
{
    glm::vec3 toAim = m_AimTarget - transform.Position;
    toAim.y = 0.0f;

    // Cursor is on the player, no direction to turn to
    if (glm::length(toAim) < 0.1f)
    {
        return;
    }

    float targetYaw = glm::degrees(std::atan2(toAim.x, toAim.z));

    // Turn the short way: 170 -> -170 is 20 degrees, not 340
    float difference = targetYaw - transform.Rotation.y;
    difference = std::remainder(difference, 360.0f);

    float maxStep = m_TurnSpeed * deltaTime;
    transform.Rotation.y += glm::clamp(difference, -maxStep, maxStep);
}

void Player::HandleMovement(float deltaTime)
{
    if (!m_IsInputEnabled)
    {
        return;
    }

    float forwardInput = -InputSystem::GetAxis(GLFW_KEY_W, GLFW_KEY_S);
    float rightInput = InputSystem::GetAxis(GLFW_KEY_A, GLFW_KEY_D);

    glm::vec3 forward(0.0f, 0.0f, -1.0f);
    glm::vec3 right(1.0f, 0.0f, 0.0f);
    if (m_Camera)
    {
        // Keep only the floor part, so looking down doesn't slow the player
        forward = glm::normalize(glm::vec3(m_Camera->Front.x, 0.0f, m_Camera->Front.z));
        right = glm::normalize(glm::vec3(m_Camera->Right.x, 0.0f, m_Camera->Right.z));
    }

    glm::vec3 direction = forward * forwardInput + right * rightInput;

    // Normalized so diagonal movement isn't faster
    if (glm::length(direction) > 0.0f)
    {
        transform.Position += glm::normalize(direction) * m_MovementSpeed * deltaTime;
        transform.Position.x = glm::clamp(transform.Position.x, -m_ArenaHalfSize, m_ArenaHalfSize);
        transform.Position.z = glm::clamp(transform.Position.z, -m_ArenaHalfSize, m_ArenaHalfSize);
    }
}
