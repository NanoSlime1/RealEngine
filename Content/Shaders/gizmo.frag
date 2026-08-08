#version 460 core

out vec4 FragColor;

// Gizmos are not lit, they just show where something is
uniform vec3 u_Color;

void main()
{
    FragColor = vec4(u_Color, 1.0);
}
