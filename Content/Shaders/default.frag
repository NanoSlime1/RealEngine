#version 460 core

in vec3 v_Color;
in vec2 v_TexCoord;
in vec3 v_Normal;
in vec3 v_WorldPos;

out vec4 FragColor;

// Multiple texture samplers
uniform sampler2D u_Texture1; // Base / Diffuse texture
uniform sampler2D u_Texture2; // Secondary / Detail texture
uniform float u_MixValue;     // Blending factor between textures (0.0 to 1.0)

uniform vec3 u_ViewPos;
uniform vec3 u_LightDirection;
uniform vec3 u_LightColor;

const float AmbientStrength = 0.15;
const float SpecularStrength = 0.3;
const float Shininess = 32.0;

void main()
{
    vec4 tex1 = texture(u_Texture1, v_TexCoord);
    vec4 tex2 = texture(u_Texture2, v_TexCoord);

    // Blend the two textures based on mix value
    vec4 baseColor = mix(tex1, tex2, u_MixValue) * vec4(v_Color, 1.0);

    vec3 normal = normalize(v_Normal);
    vec3 toLight = -u_LightDirection;
    vec3 toCamera = normalize(u_ViewPos - v_WorldPos);

    vec3 ambient = AmbientStrength * u_LightColor;

    float diffuseFactor = max(dot(normal, toLight), 0.0);
    vec3 diffuse = diffuseFactor * u_LightColor;

    vec3 halfway = normalize(toLight + toCamera);
    float specularFactor = pow(max(dot(normal, halfway), 0.0), Shininess);
    vec3 specular = SpecularStrength * specularFactor * u_LightColor;

    FragColor = vec4((ambient + diffuse) * baseColor.rgb + specular, baseColor.a);
}