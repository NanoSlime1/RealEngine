#include "Window.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

Window::~Window()
{
    Destroy();
}

bool Window::Create(const WindowSettings& settings)
{
    if (!glfwInit())
    {
        std::cout << "Failed to initialize GLFW" << std::endl;
        return false;
    }
    m_IsGlfwInitialized = true;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    m_Handle = glfwCreateWindow(settings.Width, settings.Height, settings.Title.c_str(), nullptr, nullptr);
    if (!m_Handle)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        Destroy();
        return false;
    }
    
    m_Width = settings.Width;
    m_Height = settings.Height;
    glfwSetWindowUserPointer(m_Handle, this);

    glfwMakeContextCurrent(m_Handle);
    glfwSetFramebufferSizeCallback(m_Handle, FramebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        Destroy();
        return false;
    }

    SetVSync(true);
    return true;
}

void Window::Destroy()
{
    if (m_Handle)
    {
        glfwDestroyWindow(m_Handle);
        m_Handle = nullptr;
    }

    if (m_IsGlfwInitialized)
    {
        glfwTerminate();
        m_IsGlfwInitialized = false;
    }
}

float Window::GetAspectRatio() const
{
    if (m_Height == 0)
    {
        return 1.0f;
    }
    return static_cast<float>(m_Width) / static_cast<float>(m_Height);
}

bool Window::ShouldClose() const
{
    return glfwWindowShouldClose(m_Handle);
}

void Window::SwapBuffers() const
{
    glfwSwapBuffers(m_Handle);
}

void Window::SetVSync(bool enabled)
{
    // Applies to the current context, which is this window's
    glfwSwapInterval(enabled ? 1 : 0);
    m_IsVSync = enabled;
}

void Window::PollEvents()
{
    glfwPollEvents();
}

void Window::FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    self->m_Width = width;
    self->m_Height = height;

    glViewport(0, 0, width, height);
}
