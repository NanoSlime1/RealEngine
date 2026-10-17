#pragma once

#include <vector>
#include <memory>
#include <glm/glm.hpp>

#include "Renderer/Buffers/IndexBuffer.h"
#include "Renderer/Buffers/VertexArray.h"
#include "Renderer/Buffers/VertexBuffer.h"

struct Vertex
{
    glm::vec3 Position;
    glm::vec3 Color;
    glm::vec2 TexCoords;
    glm::vec3 Normal;

    // Tangent = texture right (U), Bitangent = texture up (V), Normal = out of the surface.
    glm::vec3 Tangent;
    glm::vec3 Bitangent;
};

class Mesh
{
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh() = default;

    void Draw() const;
    void DrawInstanced(unsigned int instanceCount) const;

private:
    VertexArray m_VAO;
    VertexBuffer m_VBO;
    std::unique_ptr<IndexBuffer> m_EBO;
    unsigned int m_IndexCount = 0;
};