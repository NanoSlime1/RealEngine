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

// Point lights without shadows: scene lamps, bullets, flashes. Size must match Renderer.h
const int MaxDynamicLights = 64;
uniform int u_DynamicLightCount;
uniform vec3 u_DynamicLightPositions[MaxDynamicLights];
uniform vec3 u_DynamicLightColors[MaxDynamicLights];
uniform float u_DynamicLightRadii[MaxDynamicLights];

uniform sampler2DShadow u_ShadowMap;

// The floor: two grounds mixed in patches, and a third one along the paths
uniform float u_IsTerrain;
uniform sampler2D u_PatchDiffuse;
uniform sampler2D u_PatchNormal;
uniform sampler2D u_PathDiffuse;
uniform sampler2D u_PathNormal;

// Glow, not affected by lights
uniform vec3 u_Emissive;

const vec3 SkyColor = vec3(0.04, 0.05, 0.08);
const vec3 GroundColor = vec3(0.03, 0.02, 0.015);
const float SpecularStrength = 0.3;
const float Shininess = 32.0;

float Random(vec2 cell)
{
    return fract(sin(dot(cell, vec2(127.1, 311.7))) * 43758.5453);
}

// Smooth value noise, 0..1
float Noise(vec2 point)
{
    vec2 cell = floor(point);
    vec2 t = smoothstep(0.0, 1.0, fract(point));
    return mix(mix(Random(cell), Random(cell + vec2(1.0, 0.0)), t.x),
               mix(Random(cell + vec2(0.0, 1.0)), Random(cell + vec2(1.0, 1.0)), t.x), t.y);
}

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

    if (u_IsTerrain > 0.5)
    {
        vec2 ground = v_WorldPos.xz;
        float patches = smoothstep(0.33, 0.48, Noise(ground / 9.0) * 0.7 + Noise(ground / 2.5) * 0.3);

        // shortcut: the paths are the cross of the graveyard map, needs a mask texture once maps differ
        float toPath = abs(ground.x);
        if (ground.y < -37.0)
        {
            toPath = 100.0;
        }
        toPath = min(toPath, abs(ground.y)) + (Noise(ground * 1.3) - 0.5) * 1.2;
        float path = 1.0 - smoothstep(1.1, 1.8, toPath);

        vec3 diffuse = mix(texture(u_Texture1, v_TexCoord).rgb, texture(u_PatchDiffuse, v_TexCoord).rgb, patches);
        baseColor.rgb = mix(diffuse, texture(u_PathDiffuse, v_TexCoord).rgb, path);

        vec3 mapNormal = mix(texture(u_NormalMap, v_TexCoord).rgb, texture(u_PatchNormal, v_TexCoord).rgb, patches);
        mapNormal = mix(mapNormal, texture(u_PathNormal, v_TexCoord).rgb, path);
        normal = normalize(v_TBN * (mapNormal * 2.0 - 1.0));

        specularMask = 0.05;
    }

    vec3 color = mix(GroundColor, SkyColor, (normal.y + 1.0) * 0.5) * baseColor.rgb;

    // Sun
    vec3 toSun = -u_LightDirection;
    float shadow = CalculateShadow(normalize(v_Normal), toSun);
    color += (1.0 - shadow) * CalculateLight(toSun, u_LightColor, normal, toCamera, baseColor.rgb, specularMask);

    // Smoothly to zero at radius
    for (int i = 0; i < u_DynamicLightCount; ++i)
    {
        vec3 toLight = u_DynamicLightPositions[i] - v_WorldPos;
        float lightDistance = max(length(toLight), 0.0001);
        float lightFalloff = clamp(1.0 - lightDistance / u_DynamicLightRadii[i], 0.0, 1.0);
        if (lightFalloff <= 0.0)
        {
            continue;
        }
        color += lightFalloff * lightFalloff * CalculateLight(toLight / lightDistance, u_DynamicLightColors[i], normal, toCamera, baseColor.rgb, specularMask);
    }

    color += u_Emissive;

    // Above 1 on purpose, so a hit also catches a bit of bloom
    color = mix(color, vec3(1.5), v_Flash);

    // Linear HDR, tonemapping and gamma happen in post.frag
    FragColor = vec4(color, baseColor.a);
}
