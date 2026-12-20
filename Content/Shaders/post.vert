#version 460 core

out vec2 v_TexCoord;

// One triangle bigger than the screen covers every pixel, no vertex buffer needed
const vec2 Positions[3] = vec2[](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));

void main()
{
    vec2 position = Positions[gl_VertexID];
    v_TexCoord = position * 0.5 + 0.5;
    gl_Position = vec4(position, 0.0, 1.0);
}
