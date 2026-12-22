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

    // On: SwapBuffers waits for the monitor, FPS is capped at its refresh rate
    void SetVSync(bool enabled);
    bool IsVSync() const { return m_IsVSync; }
    static void PollEvents();

    GLFWwindow* GetNative() const { return m_Handle; }

private:
    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
    
    void SaveState() const;
    void LoadState();
    static bool IsOnAnyMonitor(int x, int y);
    
    int m_Width = 0;
    int m_Height = 0;
    
    GLFWwindow* m_Handle = nullptr;
    bool m_IsGlfwInitialized = false;
    bool m_IsVSync = true;
};
