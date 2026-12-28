#version 460 core

layout (location = 0) in vec3 aPos;   // AttributeLocation::Position
layout (location = 1) in vec3 aColor; // AttributeLocation::Color
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aNormal;
layout (location = 4) in vec3 aTangent;
layout (location = 5) in vec3 aBitangent;

layout(std430, binding = 0) readonly buffer Instances
{
    mat4 Models[];
};

layout(std430, binding = 1) readonly buffer InstanceFlashes
{
    float Flashes[];
};

out vec3 v_Color;
out vec2 v_TexCoord;
out vec3 v_Normal;
out vec3 v_WorldPos;
out mat3 v_TBN;
out vec4 v_LightSpacePos;
out float v_Flash;

uniform mat4 u_LightSpaceMatrix;
// Start of this batch in Models
uniform int u_InstanceOffset;
uniform mat4 u_ViewProjection;

void main()
{
    mat4 model = Models[u_InstanceOffset + gl_InstanceID];
    v_Flash = Flashes[u_InstanceOffset + gl_InstanceID];
    v_WorldPos = vec3(model * vec4(aPos, 1.0));
    gl_Position = u_ViewProjection * vec4(v_WorldPos, 1.0);

    v_Color = aColor;
    v_TexCoord = aTexCoord;
    
    // Dividing by the squared scale keeps normals right under non-uniform scale, cheaper than inverse()
    mat3 normalMatrix = mat3(model[0].xyz / dot(model[0].xyz, model[0].xyz),
                             model[1].xyz / dot(model[1].xyz, model[1].xyz),
                             model[2].xyz / dot(model[2].xyz, model[2].xyz));
    v_Normal = normalMatrix * aNormal;
    v_LightSpacePos = u_LightSpaceMatrix * vec4(v_WorldPos, 1.0);
    
    vec3 T = normalize(normalMatrix * aTangent);
    vec3 B = normalize(normalMatrix * aBitangent);
    vec3 N = normalize(v_Normal);
    v_TBN = mat3(T, B, N);
}