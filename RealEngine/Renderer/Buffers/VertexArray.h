#pragma once

#include "VertexBuffer.h"

class VertexArray
{
public:
    unsigned int ID;

    VertexArray();
    ~VertexArray();

    VertexArray(const VertexArray&) = delete;
    VertexArray& operator=(const VertexArray&) = delete;

    void Bind() const;
    void Unbind() const;

    void AddBuffer(const VertexBuffer& vb, unsigned int index, int count, unsigned int type, bool normalized, int stride, const void* pointer);
};