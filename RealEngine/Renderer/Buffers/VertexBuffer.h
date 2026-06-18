#pragma once

class VertexBuffer
{
public:
    unsigned int ID;

    VertexBuffer(const void* data, unsigned int size);
    ~VertexBuffer();
    
    VertexBuffer(const VertexBuffer&) = delete;
    VertexBuffer& operator=(const VertexBuffer&) = delete;

    void Bind() const;
    void Unbind() const;
};