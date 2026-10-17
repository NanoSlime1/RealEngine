#version 460 core

layout (location = 0) in vec3 aPos;

layout(std430, binding = 0) readonly buffer Instances
{
    mat4 Models[];
};

uniform mat4 u_LightSpaceMatrix;

void main()
{
    gl_Position = u_LightSpaceMatrix * Models[gl_InstanceID] * vec4(aPos, 1.0);
}
