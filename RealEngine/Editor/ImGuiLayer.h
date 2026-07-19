#pragma once

struct GLFWwindow;

class ImGuiLayer
{
public:
    ImGuiLayer() = default;
    ~ImGuiLayer();

    ImGuiLayer(const ImGuiLayer&) = delete;
    ImGuiLayer& operator=(const ImGuiLayer&) = delete;

    // Must be called after InputSystem::Initialize, so ImGui can chain our GLFW callbacks
    void Initialize(GLFWwindow* window);
    void Shutdown();

    void BeginFrame();
    void EndFrame();

    bool WantsMouse() const;

private:
    bool m_IsInitialized = false;
};
