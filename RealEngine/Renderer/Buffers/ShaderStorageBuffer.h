#pragma once

#include <cstddef>

class ShaderStorageBuffer
{
public:
    unsigned int ID = 0;

    ShaderStorageBuffer();
    ~ShaderStorageBuffer();
    
    ShaderStorageBuffer(const ShaderStorageBuffer&) = delete;
    ShaderStorageBuffer& operator=(const ShaderStorageBuffer&) = delete;
    
    void SetData(const void* data, size_t size);

    void Bind(unsigned int binding) const;
};