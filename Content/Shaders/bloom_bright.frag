#version 460 core

in vec2 v_TexCoord;

out vec4 FragColor;

uniform sampler2D u_SceneTexture;
uniform float u_Threshold;

void main()
{
    vec3 color = texture(u_SceneTexture, v_TexCoord).rgb;

    // Only the part above the threshold glows, so normal lit surfaces stay clean
    FragColor = vec4(max(color - u_Threshold, 0.0), 1.0);
}
