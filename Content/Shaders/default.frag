#version 460 core

in vec3 v_Color;
in vec2 v_TexCoord;
in vec3 v_Normal;
in vec3 v_WorldPos;
in mat3 v_TBN;

out vec4 FragColor;

// Multiple texture samplers
uniform sampler2D u_Texture1; // Base / Diffuse texture
uniform sampler2D u_Texture2; // Secondary / Detail texture
uniform float u_MixValue;     // Blending factor between textures (0.0 to 1.0)

uniform sampler2D u_SpecularMap;
uniform sampler2D u_NormalMap;
uniform float u_HasSpecularMap;
uniform float u_HasNormalMap;

uniform vec3 u_ViewPos;
uniform vec3 u_LightDirection;
uniform vec3 u_LightColor;

uniform vec3 u_PointLightPosition;
uniform vec3 u_PointLightColor;
uniform float u_PointLightRadius;

const float AmbientStrength = 0.15;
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

void main()
{
    vec4 tex1 = texture(u_Texture1, v_TexCoord);
    vec4 tex2 = texture(u_Texture2, v_TexCoord);

    // Blend the two textures based on mix value
    vec4 baseColor = mix(tex1, tex2, u_MixValue) * vec4(v_Color, 1.0);

    vec3 normal = normalize(v_Normal);
    if (u_HasNormalMap > 0.5)
    {
        vec3 mapNormal = texture(u_NormalMap, v_TexCoord).rgb * 2.0 - 1.0;
        normal = normalize(v_TBN * mapNormal);
    }

    vec3 toCamera = normalize(u_ViewPos - v_WorldPos);
    
    float specularMask = u_HasSpecularMap > 0.5 ? texture(u_SpecularMap, v_TexCoord).r : SpecularStrength;

    vec3 color = AmbientStrength * u_LightColor * baseColor.rgb;

    // Sun
    color += CalculateLight(-u_LightDirection, u_LightColor, normal, toCamera, baseColor.rgb, specularMask);

    // Point light, smoothly to zero at radius
    vec3 toPointLight = u_PointLightPosition - v_WorldPos;
    float distance = length(toPointLight);
    float falloff = clamp(1.0 - distance / u_PointLightRadius, 0.0, 1.0);
    float attenuation = falloff * falloff;
    color += attenuation * CalculateLight(toPointLight / distance, u_PointLightColor, normal, toCamera, baseColor.rgb, specularMask);

    FragColor = vec4(color, baseColor.a);
}
