#include "Mesh.h"
#include <glad/glad.h>
#include <cstddef>
#include <memory>

#include "Renderer/Utils/RenderConstants.h"
#include "Renderer/Buffers/IndexBuffer.h"

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
    : m_VBO(vertices.data(), static_cast<unsigned int>(vertices.size() * sizeof(Vertex))),
      m_IndexCount(static_cast<unsigned int>(indices.size()))
{
    // Bind attributes using direct GLM member offsets
    m_VAO.AddBuffer(m_VBO, AttributeLocation::Position, 3, GL_FLOAT, false, sizeof(Vertex), (void*)offsetof(Vertex, Position));
    m_VAO.AddBuffer(m_VBO, AttributeLocation::Color, 3, GL_FLOAT, false, sizeof(Vertex), (void*)offsetof(Vertex, Color));
    m_VAO.AddBuffer(m_VBO, AttributeLocation::TexCoord, 2, GL_FLOAT, false, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
    m_VAO.AddBuffer(m_VBO, AttributeLocation::Normal, 3, GL_FLOAT, false, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
    m_VAO.AddBuffer(m_VBO, AttributeLocation::Tangent, 3, GL_FLOAT, false, sizeof(Vertex), (void*)offsetof(Vertex, Tangent));
    m_VAO.AddBuffer(m_VBO, AttributeLocation::Bitangent, 3, GL_FLOAT, false, sizeof(Vertex), (void*)offsetof(Vertex, Bitangent));

    m_EBO = std::make_unique<IndexBuffer>(indices.data(), static_cast<unsigned int>(indices.size()));
    
    if (!vertices.empty())
    {
        glm::vec3 minPoint = vertices[0].Position;
        glm::vec3 maxPoint = vertices[0].Position;

        for (size_t i = 1; i < vertices.size(); ++i)
        {
            minPoint = glm::min(minPoint, vertices[i].Position);
            maxPoint = glm::max(maxPoint, vertices[i].Position);
        }

        m_AABB.MinPoint = minPoint;
        m_AABB.MaxPoint = maxPoint;
    }
}

void Mesh::Draw() const
{
    m_VAO.Bind();
    
    if (m_EBO)
    {
        m_EBO->Bind();
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_IndexCount), GL_UNSIGNED_INT, nullptr);
    }
}

void Mesh::DrawInstanced(unsigned int instanceCount) const
{
    m_VAO.Bind();
    
    if (m_EBO)
    {
        m_EBO->Bind();
        glDrawElementsInstanced(GL_TRIANGLES, m_IndexCount, GL_UNSIGNED_INT, nullptr, instanceCount);
    }
}
