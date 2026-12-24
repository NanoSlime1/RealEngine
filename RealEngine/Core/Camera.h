#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum class CameraMovement
{
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

constexpr float YAW          = -90.0f;
constexpr float PITCH        =  0.0f;
constexpr float SPEED        =  2.5f;
constexpr float SENSITIVITY  =  0.1f;
constexpr float FOV          =  45.0f;
constexpr float SPEEDSTEP    = 1.25f;
constexpr float MINSPEED     = 0.1f;
constexpr float MAXSPEED     = 200.0f;

class Camera
{
public:
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    float Yaw;
    float Pitch;

    float MovementSpeed;
    float MouseSensitivity;
    float Fov;
    
    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f), 
           glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), 
           float yaw = YAW, 
           float pitch = PITCH);

    glm::mat4 GetViewMatrix() const;
    glm::mat4 GetProjectionMatrix(float aspectRatio, float nearPlane = 0.1f, float farPlane = 1000.0f) const;
    
    void ProcessKeyboard(CameraMovement direction, float deltaTime);
    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true);
    void SetRotation(float yaw, float pitch);

    // Ray from the camera through a screen point
    void ScreenPointToRay(float screenX, float screenY, float screenWidth, float screenHeight,
                          glm::vec3& outOrigin, glm::vec3& outDirection) const;

    // Scroll changes the movement speed
    void ProcessMouseScroll(float yoffset);
    
    void Update(float deltaTime);

private:
    void UpdateCameraVectors();
};