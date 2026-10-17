#include "Camera.h"
#include "InputSystem.h"
#include <cmath>

Camera::Camera(glm::vec3 position, glm::vec3 up, float yaw, float pitch)
    : Front(glm::vec3(0.0f, 0.0f, -1.0f)),
      MovementSpeed(SPEED),
      MouseSensitivity(SENSITIVITY),
      Fov(FOV),
      Position(position),
      WorldUp(up),
      Yaw(yaw),
      Pitch(pitch)
{
    UpdateCameraVectors();
}

glm::mat4 Camera::GetViewMatrix() const
{
    return glm::lookAt(Position, Position + Front, Up);
}

glm::mat4 Camera::GetProjectionMatrix(float aspectRatio, float nearPlane, float farPlane) const
{
    return glm::perspective(glm::radians(Fov), aspectRatio, nearPlane, farPlane);
}

void Camera::ProcessKeyboard(CameraMovement direction, float deltaTime)
{
    float velocity = MovementSpeed * deltaTime;
    
    if (direction == CameraMovement::FORWARD)
        Position += Front * velocity;
    if (direction == CameraMovement::BACKWARD)
        Position -= Front * velocity;
    if (direction == CameraMovement::LEFT)
        Position -= Right * velocity;
    if (direction == CameraMovement::RIGHT)
        Position += Right * velocity;
    if (direction == CameraMovement::UP)
        Position += WorldUp * velocity;
    if (direction == CameraMovement::DOWN)
        Position -= WorldUp * velocity;
}

void Camera::ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch)
{
    xoffset *= MouseSensitivity;
    yoffset *= MouseSensitivity;

    Yaw   += xoffset;
    Pitch += yoffset;

    // Make sure that when pitch is out of bounds, screen doesn't get flipped
    if (constrainPitch)
    {
        if (Pitch > 89.0f)
            Pitch = 89.0f;
        if (Pitch < -89.0f)
            Pitch = -89.0f;
    }

    // Update Front, Right and Up Vectors using the updated Euler angles
    UpdateCameraVectors();
}

void Camera::ProcessMouseScroll(float yoffset)
{
    constexpr float speedStep = 1.25f;
    constexpr float minSpeed = 0.1f;
    constexpr float maxSpeed = 100.0f;

    MovementSpeed *= std::pow(speedStep, yoffset);
    MovementSpeed = glm::clamp(MovementSpeed, minSpeed, maxSpeed);
}

void Camera::Update(float deltaTime)
{
    // Keyboard processing
    if (InputSystem::IsKeyPressed(GLFW_KEY_W))
        ProcessKeyboard(CameraMovement::FORWARD, deltaTime);
    if (InputSystem::IsKeyPressed(GLFW_KEY_S))
        ProcessKeyboard(CameraMovement::BACKWARD, deltaTime);
    if (InputSystem::IsKeyPressed(GLFW_KEY_A))
        ProcessKeyboard(CameraMovement::LEFT, deltaTime);
    if (InputSystem::IsKeyPressed(GLFW_KEY_D))
        ProcessKeyboard(CameraMovement::RIGHT, deltaTime);
    if (InputSystem::IsKeyPressed(GLFW_KEY_SPACE))
        ProcessKeyboard(CameraMovement::UP, deltaTime);
    if (InputSystem::IsKeyPressed(GLFW_KEY_LEFT_SHIFT))
        ProcessKeyboard(CameraMovement::DOWN, deltaTime);

    // Mouse processing
    float mouseOffsetX = InputSystem::GetMouseOffsetX();
    float mouseOffsetY = InputSystem::GetMouseOffsetY();
    if (mouseOffsetX != 0.0f || mouseOffsetY != 0.0f)
    {
        ProcessMouseMovement(mouseOffsetX, mouseOffsetY);
    }

    // Scroll processing
    float scrollOffset = InputSystem::GetScrollOffset();
    if (scrollOffset != 0.0f)
    {
        ProcessMouseScroll(scrollOffset);
    }
}

void Camera::UpdateCameraVectors()
{
    // Calculate the new Front vector
    glm::vec3 front;
    front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
    front.y = sin(glm::radians(Pitch));
    front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
    Front = glm::normalize(front);
    
    // Normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
    Right = glm::normalize(glm::cross(Front, WorldUp));  
    Up    = glm::normalize(glm::cross(Right, Front));
}
