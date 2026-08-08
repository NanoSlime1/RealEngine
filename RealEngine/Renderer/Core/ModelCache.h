#pragma once

#include <string>
#include <vector>
#include <memory>
#include "Renderer/Core/Mesh.h"

struct MeshData
{
    std::string Name;
    std::string DiffuseTexture;
    std::string SpecularTexture;
    std::string NormalTexture;
    std::vector<Vertex> Vertices;
    std::vector<unsigned int> Indices;
};

class ModelCache
{
public:
    // Checks if the .rmodel cache file exists
    static bool Exists(const std::string& cachePath);

    // Saves all meshes of a model into a single binary file
    static void Save(const std::string& cachePath, const std::vector<MeshData>& meshes);

    // Loads all meshes from a single binary file
    static bool Load(const std::string& cachePath, std::vector<MeshData>& outMeshes);
};