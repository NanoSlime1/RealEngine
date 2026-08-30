#pragma once

class ShadowMap
{
public:
    explicit ShadowMap(int size);
    ~ShadowMap();

    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    void BeginRender() const;
    void EndRender() const;

    void BindTexture(unsigned int slot) const;

    int GetSize() const { return m_Size; }

private:
    unsigned int m_Framebuffer = 0;
    unsigned int m_DepthTexture = 0;
    int m_Size = 0;
};
