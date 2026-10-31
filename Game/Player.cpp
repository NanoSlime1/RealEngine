#include "Player.h"
#include "Core/InputSystem.h"

Player::Player()
    : GameObject("Player")
{
}

void Player::Update(float deltaTime)
{
    HandleMovement(deltaTime);

    GameObject::Update(deltaTime);
}

void Player::HandleMovement(float deltaTime)
{
    // RMB is used by the editor camera
    if (InputSystem::IsMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT))
    {
        return;
    }

    glm::vec3 direction(
        InputSystem::GetAxis(GLFW_KEY_A, GLFW_KEY_D),
        0.0f,
        InputSystem::GetAxis(GLFW_KEY_W, GLFW_KEY_S)
    );

    // Normalized so diagonal movement isn't faster
    if (glm::length(direction) > 0.0f)
    {
        transform.Position += glm::normalize(direction) * m_MovementSpeed * deltaTime;
    }
}
