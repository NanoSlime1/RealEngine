#version 460 core

layout (location = 0) in vec3 aPos;

layout(std430, binding = 0) readonly buffer Instances
{
    mat4 Models[];
};

uniform mat4 u_LightSpaceMatrix;
// Start of this batch in Models
uniform int u_InstanceOffset;

void main()
{
    gl_Position = u_LightSpaceMatrix * Models[u_InstanceOffset + gl_InstanceID] * vec4(aPos, 1.0);
}
