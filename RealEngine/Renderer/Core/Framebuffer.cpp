#include "Framebuffer.h"

#include <glad/glad.h>
#include <iostream>

Framebuffer::Framebuffer(int width, int height, int samples)
    : m_Width(width), m_Height(height), m_Samples(samples)
{
    Create();
}

Framebuffer::~Framebuffer()
{
    Destroy();
}

void Framebuffer::Bind() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, m_Framebuffer);
    glViewport(0, 0, m_Width, m_Height);
}

void Framebuffer::Resize(int width, int height)
{
    // Minimized window has zero size
    if (width <= 0 || height <= 0 || (width == m_Width && height == m_Height))
    {
        return;
    }

    m_Width = width;
    m_Height = height;
    Destroy();
    Create();
}

void Framebuffer::BindColorTexture(unsigned int slot) const
{
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, m_ColorTexture);
}

void Framebuffer::ResolveTo(const Framebuffer& target) const
{
    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_Framebuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target.m_Framebuffer);
    glBlitFramebuffer(0, 0, m_Width, m_Height, 0, 0, target.m_Width, target.m_Height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Framebuffer::Create()
{
    glGenFramebuffers(1, &m_Framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, m_Framebuffer);

    if (m_Samples > 1)
    {
        // Multisampled color can't be a normal texture, and it is only resolved, never sampled
        glGenRenderbuffers(1, &m_ColorBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, m_ColorBuffer);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, m_Samples, GL_RGBA16F, m_Width, m_Height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_ColorBuffer);
    }
    else
    {
        glGenTextures(1, &m_ColorTexture);
        glBindTexture(GL_TEXTURE_2D, m_ColorTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, m_Width, m_Height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_ColorTexture, 0);
    }

    // Depth is never read in a shader, so a renderbuffer is enough
    glGenRenderbuffers(1, &m_DepthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, m_DepthBuffer);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, m_Samples > 1 ? m_Samples : 0, GL_DEPTH_COMPONENT24, m_Width, m_Height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_DepthBuffer);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cout << "[ERROR::Framebuffer] Framebuffer is not complete" << std::endl;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Framebuffer::Destroy()
{
    glDeleteFramebuffers(1, &m_Framebuffer);
    glDeleteTextures(1, &m_ColorTexture);
    glDeleteRenderbuffers(1, &m_ColorBuffer);
    glDeleteRenderbuffers(1, &m_DepthBuffer);
    m_Framebuffer = 0;
    m_ColorTexture = 0;
    m_ColorBuffer = 0;
    m_DepthBuffer = 0;
}
