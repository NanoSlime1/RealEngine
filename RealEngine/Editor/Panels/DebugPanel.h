#pragma once

struct DirectionalLight;
struct PointLight;

class DebugPanel
{
public:
    void Draw(DirectionalLight& sun, PointLight& pointLight);
};
