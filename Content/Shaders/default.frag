#version 460 core

in vec3 v_Color;
in vec2 v_TexCoord;

out vec4 FragColor;

// Multiple texture samplers
uniform sampler2D u_Texture1; // Base / Diffuse texture
uniform sampler2D u_Texture2; // Secondary / Detail texture
uniform float u_MixValue;     // Blending factor between textures (0.0 to 1.0)

void main()
{
    vec4 tex1 = texture(u_Texture1, v_TexCoord);
    vec4 tex2 = texture(u_Texture2, v_TexCoord);

    // Blend the two textures based on mix value
    FragColor = mix(tex1, tex2, u_MixValue) * vec4(v_Color, 1.0);
}