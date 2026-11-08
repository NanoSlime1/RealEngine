#include "InputSystem.h"

void InputSystem::Initialize(GLFWwindow* window)
{
    s_Window = window;

    // Register callbacks
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetCursorPosCallback(window, MousePositionCallback);
    glfwSetScrollCallback(window, ScrollCallback);
}

void InputSystem::Update()
{
    // Reset offsets after each frame
    s_MouseOffsetX = 0.0f;
    s_MouseOffsetY = 0.0f;
    s_ScrollOffset = 0.0f;
    s_JustPressedKeys.clear();
}

bool InputSystem::IsKeyJustPressed(int keyCode)
{
    return s_JustPressedKeys.contains(keyCode);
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

bool InputSystem::IsMouseButtonPressed(int button)
{
    if (!s_Window) return false;
    return glfwGetMouseButton(s_Window, button) == GLFW_PRESS;
}

void InputSystem::SetCursorCaptured(bool captured)
{
    if (!s_Window) return;

    glfwSetInputMode(s_Window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);

    // Raw input skips Windows mouse acceleration
    if (glfwRawMouseMotionSupported())
    {
        glfwSetInputMode(s_Window, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
    }

    // Switching the mode warps the cursor, ignore that jump
    s_FirstMouseInput = true;
    s_MouseOffsetX = 0.0f;
    s_MouseOffsetY = 0.0f;
}

float InputSystem::GetAxis(int negativeKey, int positiveKey)
{
    float value = 0.0f;
    if (IsKeyPressed(negativeKey))
    {
        value -= 1.0f;
    }
    
    if (IsKeyPressed(positiveKey))
    {
        value += 1.0f;
    }
    return value;
}

void InputSystem::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    // GLFW_REPEAT is ignored, holding a key shouldn't trigger it again
    if (action == GLFW_PRESS)
    {
        s_JustPressedKeys.insert(key);
    }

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
    
    s_MouseOffsetX += x - s_MouseX;
    s_MouseOffsetY += s_MouseY - y; // Reversed since Y-coordinates go from bottom to top

    s_MouseX = x;
    s_MouseY = y;
}

void InputSystem::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    s_ScrollOffset += static_cast<float>(yoffset);
}