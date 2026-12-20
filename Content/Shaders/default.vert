#version 460 core

layout (location = 0) in vec3 aPos;   // AttributeLocation::Position
layout (location = 1) in vec3 aColor; // AttributeLocation::Color
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aNormal;
layout (location = 4) in vec3 aTangent;
layout (location = 5) in vec3 aBitangent;

out vec3 v_Color;
out vec2 v_TexCoord;
out vec3 v_Normal;
out vec3 v_WorldPos;
out mat3 v_TBN;
out vec4 v_LightSpacePos;
out float v_Flash;

uniform mat4 u_MVP;
uniform mat4 u_Model;
uniform mat4 u_LightSpaceMatrix;

void main()
{
    // Only instanced objects flash, default.frag still expects the value
    v_Flash = 0.0;

    gl_Position = u_MVP * vec4(aPos, 1.0);
    v_Color = aColor;
    v_TexCoord = aTexCoord;

    // Inverse-transpose keeps normals right under non-uniform scale
    mat3 normalMatrix = mat3(transpose(inverse(u_Model)));
    v_Normal = normalMatrix * aNormal;
    v_WorldPos = vec3(u_Model * vec4(aPos, 1.0));
    v_LightSpacePos = u_LightSpaceMatrix * vec4(v_WorldPos, 1.0);

    // Converts normal map vectors from texture space to world space
    vec3 T = normalize(normalMatrix * aTangent);
    vec3 B = normalize(normalMatrix * aBitangent);
    vec3 N = normalize(v_Normal);
    v_TBN = mat3(T, B, N);
}