#include "Primitives.h"

#include <vector>
#include <glm/gtc/constants.hpp>

#include "Renderer/Core/Mesh.h"

namespace Primitives
{
    std::shared_ptr<Mesh> CreateSphere(int segments, int rings)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        // Rings go from the top pole to the bottom pole, segments go around like longitude lines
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
                vertex.Color = glm::vec3(1.0f);
                vertex.TexCoords = glm::vec2(static_cast<float>(segment) / segments, static_cast<float>(ring) / rings);
                vertex.Normal = position;
                vertices.push_back(vertex);
            }
        }

        // Two triangles per quad between neighbouring rings and segments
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
}
