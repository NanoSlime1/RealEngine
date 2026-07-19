#version 460 core

layout (location = 0) in vec3 aPos;   // AttributeLocation::Position
layout (location = 1) in vec3 aColor; // AttributeLocation::Color
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aNormal;

out vec3 v_Color;
out vec2 v_TexCoord;
out vec3 v_Normal;
out vec3 v_WorldPos;

uniform mat4 u_MVP;
uniform mat4 u_Model;

void main()
{
    gl_Position = u_MVP * vec4(aPos, 1.0);
    v_Color = aColor;
    v_TexCoord = aTexCoord;

    // Normals need the inverse-transpose so non-uniform scale doesn't skew them
    v_Normal = mat3(transpose(inverse(u_Model))) * aNormal;
    v_WorldPos = vec3(u_Model * vec4(aPos, 1.0));
}