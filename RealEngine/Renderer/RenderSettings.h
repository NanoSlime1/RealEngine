#pragma once

// Values the renderer reads every frame, so they can be changed live from the editor
struct RenderSettings
{
    bool VSync = true;

    float Exposure = 1.0f;

    float BloomThreshold = 1.0f;
    float BloomStrength = 1.0f;
    int BloomBlurPasses = 5;

    // Lights are invisible, the marker shows where they are while editing
    bool ShowLightMarkers = true;
};
