#pragma once

class Framebuffer
{
public:
    // samples > 1 makes it multisampled (MSAA). Then it can't be read in a shader, only resolved
    Framebuffer(int width, int height, int samples = 1);
    ~Framebuffer();

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    void Bind() const;
    void Resize(int width, int height);

    void BindColorTexture(unsigned int slot) const;

    // Averages the samples of each pixel into a normal framebuffer of the same size
    void ResolveTo(const Framebuffer& target) const;

    int GetWidth() const { return m_Width; }
    int GetHeight() const { return m_Height; }

private:
    void Create();
    void Destroy();

    unsigned int m_Framebuffer = 0;
    unsigned int m_ColorTexture = 0;
    unsigned int m_ColorBuffer = 0;
    unsigned int m_DepthBuffer = 0;
    int m_Width = 0;
    int m_Height = 0;
    int m_Samples = 1;
};
