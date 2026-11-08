#pragma once

#include <GLFW/glfw3.h>
#include <unordered_map>
#include <unordered_set>

class InputSystem
{
public:
    static void Initialize(GLFWwindow* window);
    static void Update();

    // Keyboard queries
    static bool IsKeyPressed(int keyCode);
    static bool IsKeyReleased(int keyCode);
    
    // True only in the frame the key went down
    static bool IsKeyJustPressed(int keyCode);

    // Mouse queries
    static bool IsMouseButtonPressed(int button);
    static void SetCursorCaptured(bool captured);

    static float GetMouseX() { return s_MouseX; }
    static float GetMouseY() { return s_MouseY; }
    static float GetMouseOffsetX() { return s_MouseOffsetX; }
    static float GetMouseOffsetY() { return s_MouseOffsetY; }
    static float GetScrollOffset() { return s_ScrollOffset; }
    
    // Returns -1, 0 or 1
    static float GetAxis(int negativeKey, int positiveKey);

private:
    // GLFW Callbacks
    static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void MousePositionCallback(GLFWwindow* window, double xpos, double ypos);
    static void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);

private:
    static inline GLFWwindow* s_Window = nullptr;
    
    static inline float s_MouseX = 0.0f;
    static inline float s_MouseY = 0.0f;
    static inline float s_MouseOffsetX = 0.0f;
    static inline float s_MouseOffsetY = 0.0f;
    static inline float s_ScrollOffset = 0.0f;
    
    static inline bool s_FirstMouseInput = true;

    static inline std::unordered_set<int> s_JustPressedKeys;
};