#include "ShaderStorageBuffer.h"
#include <glad/glad.h>

ShaderStorageBuffer::ShaderStorageBuffer()
{
    glCreateBuffers(1, &ID);
}

ShaderStorageBuffer::~ShaderStorageBuffer()
{
    glDeleteBuffers(1, &ID);
}

void ShaderStorageBuffer::SetData(const void* data, size_t size)
{
    glNamedBufferData(ID, size, data, GL_DYNAMIC_DRAW);
}

void ShaderStorageBuffer::Bind(unsigned int binding) const
{
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, ID);
}
