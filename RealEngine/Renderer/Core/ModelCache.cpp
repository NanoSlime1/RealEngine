#include "ModelCache.h"
#include <fstream>
#include <iostream>

namespace
{
    // File signature: the bytes "RMDL" read as a little-endian uint32
    constexpr uint32_t CacheMagic = 0x4C444D52;
    
    constexpr uint32_t CacheVersion = 3;
}

bool ModelCache::Exists(const std::string& cachePath)
{
    std::ifstream file(cachePath, std::ios::binary);
    return file.is_open();
}

void ModelCache::Save(const std::string& cachePath, const std::vector<MeshData>& meshes)
{
    std::ofstream out(cachePath, std::ios::binary);
    if (!out.is_open())
    {
        std::cout << "[ERROR::ModelCache] Failed to create cache file: " << cachePath << std::endl;
        return;
    }

    // Write header
    out.write(reinterpret_cast<const char*>(&CacheMagic), sizeof(CacheMagic));
    out.write(reinterpret_cast<const char*>(&CacheVersion), sizeof(CacheVersion));

    // Write total mesh count
    uint32_t meshCount = static_cast<uint32_t>(meshes.size());
    out.write(reinterpret_cast<const char*>(&meshCount), sizeof(meshCount));

    // Write each mesh data
    for (const auto& mesh : meshes)
    {
        // Write mesh name length and string
        uint32_t nameLen = static_cast<uint32_t>(mesh.Name.size());
        out.write(reinterpret_cast<const char*>(&nameLen), sizeof(nameLen));
        out.write(mesh.Name.data(), nameLen);

        // Write diffuse texture path
        uint32_t textureLen = static_cast<uint32_t>(mesh.DiffuseTexture.size());
        out.write(reinterpret_cast<const char*>(&textureLen), sizeof(textureLen));
        out.write(mesh.DiffuseTexture.data(), textureLen);

        // Write vertices
        uint32_t vertexCount = static_cast<uint32_t>(mesh.Vertices.size());
        out.write(reinterpret_cast<const char*>(&vertexCount), sizeof(vertexCount));
        out.write(reinterpret_cast<const char*>(mesh.Vertices.data()), vertexCount * sizeof(Vertex));

        // Write indices
        uint32_t indexCount = static_cast<uint32_t>(mesh.Indices.size());
        out.write(reinterpret_cast<const char*>(&indexCount), sizeof(indexCount));
        out.write(reinterpret_cast<const char*>(mesh.Indices.data()), indexCount * sizeof(unsigned int));
    }

    std::cout << "[INFO::ModelCache] Successfully saved unified model cache to " << cachePath << std::endl;
}

bool ModelCache::Load(const std::string& cachePath, std::vector<MeshData>& outMeshes)
{
    std::ifstream in(cachePath, std::ios::binary);
    if (!in.is_open())
    {
        return false;
    }

    uint32_t magic = 0;
    uint32_t version = 0;
    in.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    in.read(reinterpret_cast<char*>(&version), sizeof(version));

    if (!in || magic != CacheMagic || version != CacheVersion)
    {
        std::cout << "[INFO::ModelCache] Cache is outdated, rebuilding: " << cachePath << std::endl;
        return false;
    }

    // 1. Read total mesh count
    uint32_t meshCount = 0;
    in.read(reinterpret_cast<char*>(&meshCount), sizeof(meshCount));
    outMeshes.resize(meshCount);

    // 2. Read each mesh data
    for (uint32_t i = 0; i < meshCount; i++)
    {
        uint32_t nameLen = 0;
        in.read(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
        outMeshes[i].Name.resize(nameLen);
        in.read(&outMeshes[i].Name[0], nameLen);

        uint32_t textureLen = 0;
        in.read(reinterpret_cast<char*>(&textureLen), sizeof(textureLen));
        outMeshes[i].DiffuseTexture.resize(textureLen);
        in.read(outMeshes[i].DiffuseTexture.data(), textureLen);

        uint32_t vertexCount = 0;
        in.read(reinterpret_cast<char*>(&vertexCount), sizeof(vertexCount));
        outMeshes[i].Vertices.resize(vertexCount);
        in.read(reinterpret_cast<char*>(outMeshes[i].Vertices.data()), vertexCount * sizeof(Vertex));

        uint32_t indexCount = 0;
        in.read(reinterpret_cast<char*>(&indexCount), sizeof(indexCount));
        outMeshes[i].Indices.resize(indexCount);
        in.read(reinterpret_cast<char*>(outMeshes[i].Indices.data()), indexCount * sizeof(unsigned int));
    }

    std::cout << "[INFO::ModelCache] Successfully loaded unified model from cache: " << cachePath << std::endl;
    return true;
}