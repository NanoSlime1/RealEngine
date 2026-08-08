#include "ModelCache.h"
#include <fstream>
#include <iostream>

namespace
{
    // File signature: the bytes "RMDL" read as a little-endian uint32
    constexpr uint32_t CacheMagic = 0x4C444D52;
    
    constexpr uint32_t CacheVersion = 4;

    void WriteString(std::ofstream& out, const std::string& value)
    {
        uint32_t length = static_cast<uint32_t>(value.size());
        out.write(reinterpret_cast<const char*>(&length), sizeof(length));
        out.write(value.data(), length);
    }

    void ReadString(std::ifstream& in, std::string& value)
    {
        uint32_t length = 0;
        in.read(reinterpret_cast<char*>(&length), sizeof(length));
        value.resize(length);
        in.read(value.data(), length);
    }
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
        WriteString(out, mesh.Name);
        WriteString(out, mesh.DiffuseTexture);
        WriteString(out, mesh.SpecularTexture);
        WriteString(out, mesh.NormalTexture);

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
        ReadString(in, outMeshes[i].Name);
        ReadString(in, outMeshes[i].DiffuseTexture);
        ReadString(in, outMeshes[i].SpecularTexture);
        ReadString(in, outMeshes[i].NormalTexture);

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