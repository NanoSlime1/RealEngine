#version 460 core

in vec3 v_Color;
in vec2 v_TexCoord;
in vec3 v_Normal;
in vec3 v_WorldPos;
in mat3 v_TBN;
in vec4 v_LightSpacePos;
in float v_Flash;

out vec4 FragColor;

// Multiple texture samplers
uniform sampler2D u_Texture1; // Base / Diffuse texture
uniform sampler2D u_Texture2; // Secondary / Detail texture
uniform float u_MixValue;     // Blending factor between textures (0.0 to 1.0)

uniform sampler2D u_SpecularMap;
uniform sampler2D u_NormalMap;
uniform float u_HasDiffuseMap;
uniform float u_HasSpecularMap;
uniform float u_HasNormalMap;

uniform vec3 u_ViewPos;
uniform vec3 u_LightDirection;
uniform vec3 u_LightColor;

uniform vec3 u_PointLightPosition;
uniform vec3 u_PointLightColor;
uniform float u_PointLightRadius;

// Lights without shadows, like bullets. Size must match Renderer.h
const int MaxDynamicLights = 16;
uniform int u_DynamicLightCount;
uniform vec3 u_DynamicLightPositions[MaxDynamicLights];
uniform vec3 u_DynamicLightColors[MaxDynamicLights];
uniform float u_DynamicLightRadii[MaxDynamicLights];

uniform sampler2DShadow u_ShadowMap;

// Glow, not affected by lights
uniform vec3 u_Emissive;

const vec3 SkyColor = vec3(0.04, 0.05, 0.08);
const vec3 GroundColor = vec3(0.03, 0.02, 0.015);
const float SpecularStrength = 0.3;
const float Shininess = 32.0;

// Diffuse + specular from one light, without ambient and attenuation
vec3 CalculateLight(vec3 toLight, vec3 lightColor, vec3 normal, vec3 toCamera, vec3 baseColor, float specularMask)
{
    float diffuseFactor = max(dot(normal, toLight), 0.0);
    vec3 diffuse = diffuseFactor * lightColor * baseColor;

    vec3 halfway = normalize(toLight + toCamera);
    float specularFactor = pow(max(dot(normal, halfway), 0.0), Shininess);
    vec3 specular = specularMask * specularFactor * lightColor;

    return diffuse + specular;
}

// 0 = fully lit by the sun, 1 = fully in shadow
float CalculateShadow(vec3 normal, vec3 toLight)
{
    // To 0..1 shadow map coordinates
    vec3 coords = v_LightSpacePos.xyz / v_LightSpacePos.w;
    coords = coords * 0.5 + 0.5;

    // Outside the area the shadow map covers
    if (coords.z > 1.0)
    {
        return 0.0;
    }

    // Against shadow acne
    float bias = max(0.005 * (1.0 - dot(normal, toLight)), 0.0005);

    // PCF: 3x3 average for softer edges. The GPU compares and filters each sample itself
    float lit = 0.0;
    vec2 texelSize = 1.0 / vec2(textureSize(u_ShadowMap, 0));
    for (int x = -1; x <= 1; x++)
    {
        for (int y = -1; y <= 1; y++)
        {
            vec2 uv = coords.xy + vec2(x, y) * texelSize;
            lit += texture(u_ShadowMap, vec3(uv, coords.z - bias));
        }
    }
    return 1.0 - lit / 9.0;
}

void main()
{
    // Vertex colors are picked by eye, so they are sRGB too
    vec4 baseColor = vec4(pow(v_Color, vec3(2.2)), 1.0);
    if (u_HasDiffuseMap > 0.5)
    {
        vec4 tex1 = texture(u_Texture1, v_TexCoord);
        vec4 tex2 = texture(u_Texture2, v_TexCoord);

        // Blend the two textures based on mix value
        baseColor *= mix(tex1, tex2, u_MixValue);
    }

    vec3 normal = normalize(v_Normal);
    if (u_HasNormalMap > 0.5)
    {
        vec3 mapNormal = texture(u_NormalMap, v_TexCoord).rgb * 2.0 - 1.0;
        normal = normalize(v_TBN * mapNormal);
    }

    vec3 toCamera = normalize(u_ViewPos - v_WorldPos);

    float specularMask = u_HasSpecularMap > 0.5 ? texture(u_SpecularMap, v_TexCoord).r : SpecularStrength;

    vec3 color = mix(GroundColor, SkyColor, (normal.y + 1.0) * 0.5) * baseColor.rgb;

    // Sun
    vec3 toSun = -u_LightDirection;
    float shadow = CalculateShadow(normalize(v_Normal), toSun);
    color += (1.0 - shadow) * CalculateLight(toSun, u_LightColor, normal, toCamera, baseColor.rgb, specularMask);

    // Point light, smoothly to zero at radius
    vec3 toPointLight = u_PointLightPosition - v_WorldPos;
    float distance = length(toPointLight);
    float falloff = clamp(1.0 - distance / u_PointLightRadius, 0.0, 1.0);
    float attenuation = falloff * falloff;
    color += attenuation * CalculateLight(toPointLight / distance, u_PointLightColor, normal, toCamera, baseColor.rgb, specularMask);

    for (int i = 0; i < u_DynamicLightCount; ++i)
    {
        vec3 toLight = u_DynamicLightPositions[i] - v_WorldPos;
        float lightDistance = max(length(toLight), 0.0001);
        float lightFalloff = clamp(1.0 - lightDistance / u_DynamicLightRadii[i], 0.0, 1.0);
        color += lightFalloff * lightFalloff * CalculateLight(toLight / lightDistance, u_DynamicLightColors[i], normal, toCamera, baseColor.rgb, specularMask);
    }

    color += u_Emissive;

    // Above 1 on purpose, so a hit also catches a bit of bloom
    color = mix(color, vec3(1.5), v_Flash);

    // Linear HDR, tonemapping and gamma happen in post.frag
    FragColor = vec4(color, baseColor.a);
}
