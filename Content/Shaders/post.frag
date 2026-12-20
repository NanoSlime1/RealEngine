#version 460 core

in vec2 v_TexCoord;

out vec4 FragColor;

uniform sampler2D u_SceneTexture;
uniform sampler2D u_BloomTexture;
uniform float u_BloomStrength;
uniform float u_Exposure;

// ACES filmic curve, fitted by Krzysztof Narkowicz
vec3 ACES(vec3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    vec3 hdrColor = texture(u_SceneTexture, v_TexCoord).rgb;
    hdrColor += texture(u_BloomTexture, v_TexCoord).rgb * u_BloomStrength;

    vec3 color = ACES(hdrColor * u_Exposure);

    // Lighting is done in linear space, the monitor expects sRGB
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
