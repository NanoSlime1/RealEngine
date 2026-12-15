#include "Texture.h"
#include <glad/glad.h>
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

Texture::Texture(const std::string& path, bool bHasAlpha, bool bIsSRGB)
    : m_RendererID(0), m_FilePath(path), m_LocalBuffer(nullptr),
      m_Width(0), m_Height(0), m_BPP(0), m_HasAlpha(bHasAlpha)
{
    stbi_set_flip_vertically_on_load(1);

    // Load 4 channels for RGBA or 3 channels for RGB
    int desiredChannels = m_HasAlpha ? 4 : 3;
    m_LocalBuffer = stbi_load(path.c_str(), &m_Width, &m_Height, &m_BPP, desiredChannels);

    if (!m_LocalBuffer)
    {
        std::cout << "Failed to load texture: " << path << std::endl;
        return;
    }

    glGenTextures(1, &m_RendererID);
    glBindTexture(GL_TEXTURE_2D, m_RendererID);

    // Set 1-byte pixel alignment so RGB textures with arbitrary widths don't skew
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Set texture filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Set texture wrapping parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Determine formats based on m_HasAlpha
    // sRGB formats make the GPU convert to linear on every read
    GLenum internalFormat = m_HasAlpha ? GL_RGBA8 : GL_RGB8;
    if (bIsSRGB)
    {
        internalFormat = m_HasAlpha ? GL_SRGB8_ALPHA8 : GL_SRGB8;
    }
    GLenum dataFormat = m_HasAlpha ? GL_RGBA : GL_RGB;

    // Upload pixel data to GPU VRAM
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, m_Width, m_Height, 0, dataFormat, GL_UNSIGNED_BYTE, m_LocalBuffer);
    glGenerateMipmap(GL_TEXTURE_2D);

    // Restore default 4-byte alignment
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    glBindTexture(GL_TEXTURE_2D, 0);

    if (m_LocalBuffer)
    {
        stbi_image_free(m_LocalBuffer);
    }
}

Texture::~Texture()
{
    glDeleteTextures(1, &m_RendererID);
}

void Texture::Bind(unsigned int slot) const
{
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, m_RendererID);
}

void Texture::Unbind() const
{
    glBindTexture(GL_TEXTURE_2D, 0);
}