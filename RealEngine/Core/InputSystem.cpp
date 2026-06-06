#include "InputSystem.h"

void InputSystem::Initialize(GLFWwindow* window)
{
    s_Window = window;

    // Register callbacks
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetCursorPosCallback(window, MousePositionCallback);
    glfwSetScrollCallback(window, ScrollCallback);

    // Capture cursor for 3D camera
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void InputSystem::Update()
{
    // Reset offsets after each frame so continuous movement doesn't keep accumulating old delta
    s_MouseOffsetX = 0.0f;
    s_MouseOffsetY = 0.0f;
    s_ScrollOffset = 0.0f;
}

bool InputSystem::IsKeyPressed(int keyCode)
{
    if (!s_Window) return false;
    
    int state = glfwGetKey(s_Window, keyCode);
    return state == GLFW_PRESS || state == GLFW_REPEAT;
}

bool InputSystem::IsKeyReleased(int keyCode)
{
    if (!s_Window) return true;
    return glfwGetKey(s_Window, keyCode) == GLFW_RELEASE;
}

void InputSystem::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }
}

void InputSystem::MousePositionCallback(GLFWwindow* window, double xpos, double ypos)
{
    float x = static_cast<float>(xpos);
    float y = static_cast<float>(ypos);

    if (s_FirstMouseInput)
    {
        s_MouseX = x;
        s_MouseY = y;
        s_FirstMouseInput = false;
    }

    s_MouseOffsetX = x - s_MouseX;
    s_MouseOffsetY = s_MouseY - y; // Reversed since Y-coordinates go from bottom to top

    s_MouseX = x;
    s_MouseY = y;
}

void InputSystem::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    s_ScrollOffset = static_cast<float>(yoffset);
}