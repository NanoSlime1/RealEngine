#version 460 core

in vec2 v_TexCoord;

out vec4 FragColor;

uniform sampler2D u_SceneTexture;
uniform sampler2D u_BloomTexture;
uniform sampler2D u_MaskTexture;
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


    // Mask (Editor Selection)
    float maskSize = 3.0f;
    vec2 pixel = maskSize / vec2(textureSize(u_MaskTexture, 0));

    float me    = texture(u_MaskTexture, v_TexCoord).r;
    float right = texture(u_MaskTexture, v_TexCoord + vec2(pixel.x, 0.0)).r;
    float left  = texture(u_MaskTexture, v_TexCoord - vec2(pixel.x, 0.0)).r;
    float up    = texture(u_MaskTexture, v_TexCoord + vec2(0.0, pixel.y)).r;
    float down  = texture(u_MaskTexture, v_TexCoord - vec2(0.0, pixel.y)).r;

    // Mask edges are gray after MSAA, so the outline fades with them
    float neighbour = max(max(right, left), max(up, down));
    float outline = clamp(neighbour - me, 0.0, 1.0);
    FragColor.rgb = mix(FragColor.rgb, vec3(1.0, 0.6, 0.0), outline);
}
