#include "Primitives.h"

#include <vector>
#include <glm/gtc/constants.hpp>

#include "Renderer/Core/Mesh.h"

namespace Primitives
{
    std::shared_ptr<Mesh> CreateSphere(const glm::vec3& color, int segments, int rings)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        // Rings go top to bottom, segments go around
        for (int ring = 0; ring <= rings; ring++)
        {
            float theta = glm::pi<float>() * static_cast<float>(ring) / static_cast<float>(rings);

            for (int segment = 0; segment <= segments; segment++)
            {
                float phi = glm::two_pi<float>() * static_cast<float>(segment) / static_cast<float>(segments);

                glm::vec3 position(
                    std::sin(theta) * std::cos(phi),
                    std::cos(theta),
                    std::sin(theta) * std::sin(phi)
                );

                Vertex vertex{};
                vertex.Position = position;
                vertex.Color = color;
                vertex.TexCoords = glm::vec2(static_cast<float>(segment) / segments, static_cast<float>(ring) / rings);
                vertex.Normal = position;
                vertices.push_back(vertex);
            }
        }

        // Two triangles per quad
        const int verticesPerRing = segments + 1;
        for (int ring = 0; ring < rings; ring++)
        {
            for (int segment = 0; segment < segments; segment++)
            {
                unsigned int topLeft = ring * verticesPerRing + segment;
                unsigned int bottomLeft = topLeft + verticesPerRing;

                indices.insert(indices.end(), { topLeft, bottomLeft, topLeft + 1 });
                indices.insert(indices.end(), { topLeft + 1, bottomLeft, bottomLeft + 1 });
            }
        }

        return std::make_shared<Mesh>(vertices, indices);
    }

    std::shared_ptr<Mesh> CreatePlane(float size, const glm::vec3& color, float uvRepeat)
    {
        const float half = size * 0.5f;
        const glm::vec3 corners[4] = {
            { -half, 0.0f, -half },
            {  half, 0.0f, -half },
            {  half, 0.0f,  half },
            { -half, 0.0f,  half },
        };
        const glm::vec2 uvs[4] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };

        std::vector<Vertex> vertices;
        for (int i = 0; i < 4; i++)
        {
            Vertex vertex{};
            vertex.Position = corners[i];
            vertex.Color = color;
            vertex.TexCoords = uvs[i] * uvRepeat;
            vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
            vertex.Tangent = glm::vec3(1.0f, 0.0f, 0.0f);
            vertex.Bitangent = glm::vec3(0.0f, 0.0f, 1.0f);
            vertices.push_back(vertex);
        }

        std::vector<unsigned int> indices = { 0, 2, 1, 0, 3, 2 };
        return std::make_shared<Mesh>(vertices, indices);
    }
}
