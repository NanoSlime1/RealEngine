#pragma once

#include <string>

class Texture
{
public:
    Texture(const std::string& path, bool bHasAlpha = false);
    ~Texture();

    void Bind(unsigned int slot = 0) const;
    void Unbind() const;

    int GetWidth() const { return m_Width; }
    int GetHeight() const { return m_Height; }
    bool HasAlpha() const { return m_HasAlpha; }

private:
    unsigned int m_RendererID;
    std::string m_FilePath;
    unsigned char* m_LocalBuffer;
    int m_Width, m_Height, m_BPP;
    bool m_HasAlpha;
};