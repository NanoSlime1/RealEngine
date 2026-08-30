#version 460 core

layout (location = 0) in vec3 aPos;

uniform mat4 u_LightSpaceMVP;

void main()
{
    gl_Position = u_LightSpaceMVP * vec4(aPos, 1.0);
}
