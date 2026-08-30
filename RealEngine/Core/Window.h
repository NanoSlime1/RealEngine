#pragma once

#include <string>

struct GLFWwindow;

struct WindowSettings
{
    std::string Title = "Real Engine 3D";
    int Width = 1280;
    int Height = 720;
};

class Window
{
public:
    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool Create(const WindowSettings& settings);
    void Destroy();
    
    float GetAspectRatio() const;
    int GetWidth() const { return m_Width; }
    int GetHeight() const { return m_Height; }

    bool ShouldClose() const;
    void SwapBuffers() const;
    static void PollEvents();

    GLFWwindow* GetNative() const { return m_Handle; }

private:
    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
    
    int m_Width = 0;
    int m_Height = 0;

private:
    GLFWwindow* m_Handle = nullptr;
    bool m_IsGlfwInitialized = false;
};
