#version 460 core

in vec2 v_TexCoord;

out vec4 FragColor;

uniform sampler2D u_Texture;
uniform bool u_Horizontal;

// Gaussian weights for the center and 4 pixels on each side
const float Weights[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main()
{
    vec2 texelSize = 1.0 / vec2(textureSize(u_Texture, 0));
    vec2 direction = u_Horizontal ? vec2(texelSize.x, 0.0) : vec2(0.0, texelSize.y);

    vec3 result = texture(u_Texture, v_TexCoord).rgb * Weights[0];
    for (int i = 1; i < 5; ++i)
    {
        result += texture(u_Texture, v_TexCoord + direction * i).rgb * Weights[i];
        result += texture(u_Texture, v_TexCoord - direction * i).rgb * Weights[i];
    }
    FragColor = vec4(result, 1.0);
}
