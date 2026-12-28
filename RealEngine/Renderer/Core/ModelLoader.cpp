#include "ModelLoader.h"
#include "ModelCache.h"
#include "Core/Utils/FileSystem.h"
#include <iostream>
#include <map>
#include <tuple>
#include "assimp/postprocess.h"

namespace
{
    struct LoadedPart
    {
        std::string Name;
        std::weak_ptr<Mesh> MeshAsset;
        std::weak_ptr<Material> MaterialAsset;
    };

    using ModelKey = std::tuple<std::string, Shader*, bool>;

    // Weak, so GL resources die with the last object using them and not after the context
    std::map<ModelKey, std::vector<LoadedPart>> s_LoadedModels;

    std::shared_ptr<GameObject> CopyLoadedModel(const ModelKey& key)
    {
        auto found = s_LoadedModels.find(key);
        if (found == s_LoadedModels.end())
        {
            return nullptr;
        }

        auto rootObject = std::make_shared<GameObject>("ModelRoot");
        for (const LoadedPart& part : found->second)
        {
            std::shared_ptr<Mesh> mesh = part.MeshAsset.lock();
            std::shared_ptr<Material> material = part.MaterialAsset.lock();
            if (!mesh || !material)
            {
                return nullptr;
            }

            auto child = std::make_shared<GameObject>(part.Name);
            child->SetMesh(mesh);
            child->SetMaterial(material);
            rootObject->AddChild(child);
        }
        return rootObject;
    }
}

std::shared_ptr<GameObject> ModelLoader::LoadModel(const std::string& filePath, std::shared_ptr<Shader> defaultShader, bool flipUVs)
{
    const ModelKey key{ filePath, defaultShader.get(), flipUVs };
    if (std::shared_ptr<GameObject> copy = CopyLoadedModel(key))
    {
        return copy;
    }

    size_t lastDot = filePath.find_last_of('.');
    std::string cachePath = (lastDot != std::string::npos) ? filePath.substr(0, lastDot) + ".rmodel" : filePath + ".rmodel";

    size_t lastSlash = filePath.find_last_of("/\\");
    std::string directory = (lastSlash != std::string::npos) ? filePath.substr(0, lastSlash) : ".";

    std::vector<MeshData> meshes;
    if (!ModelCache::Exists(cachePath) || !ModelCache::Load(cachePath, meshes) || meshes.empty())
    {
        unsigned int flags = aiProcess_Triangulate | aiProcess_CalcTangentSpace | aiProcess_GenSmoothNormals
            | aiProcess_JoinIdenticalVertices | aiProcess_ImproveCacheLocality;

        // Texture already flips images, some models need one more flip
        if (flipUVs)
        {
            flags |= aiProcess_FlipUVs;
        }

        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(
            filePath,
            flags
        );

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            std::cout << "[ERROR::ASSIMP] " << importer.GetErrorString() << std::endl;
            return nullptr;
        }

        meshes.clear();
        ProcessNodeForCache(scene->mRootNode, scene, meshes);

        ModelCache::Save(cachePath, meshes);
    }

    std::shared_ptr<GameObject> model = BuildModel(meshes, directory, defaultShader);

    std::vector<LoadedPart>& parts = s_LoadedModels[key];
    parts.clear();
    for (const auto& child : model->GetChildren())
    {
        parts.push_back({ child->GetName(), child->GetMesh(), child->GetMaterial() });
    }

    return model;
}

std::shared_ptr<GameObject> ModelLoader::BuildModel(
    const std::vector<MeshData>& meshes,
    const std::string& directory,
    std::shared_ptr<Shader> defaultShader)
{
    struct MergedMesh
    {
        std::vector<Vertex> Vertices;
        std::vector<unsigned int> Indices;
    };
    
    using TextureSet = std::tuple<std::string, std::string, std::string>; // diffuse, specular, normal
    std::map<TextureSet, MergedMesh> meshesByTexture;

    for (const auto& meshData : meshes)
    {
        TextureSet textures{ meshData.DiffuseTexture, meshData.SpecularTexture, meshData.NormalTexture };
        MergedMesh& merged = meshesByTexture[textures];

        unsigned int vertexOffset = static_cast<unsigned int>(merged.Vertices.size());
        merged.Vertices.insert(merged.Vertices.end(), meshData.Vertices.begin(), meshData.Vertices.end());

        for (unsigned int index : meshData.Indices)
        {
            merged.Indices.push_back(index + vertexOffset);
        }
    }

    auto rootObject = std::make_shared<GameObject>("ModelRoot");

    for (const auto& [textures, merged] : meshesByTexture)
    {
        const auto& [diffusePath, specularPath, normalPath] = textures;

        auto material = std::make_shared<Material>(defaultShader);
        if (!diffusePath.empty())
        {
            material->SetTexture("u_Texture1", std::make_shared<Texture>(directory + "/" + diffusePath, false, true), 0);
        }
        if (!specularPath.empty())
        {
            material->SetTexture("u_SpecularMap", std::make_shared<Texture>(directory + "/" + specularPath), 1);
        }
        if (!normalPath.empty())
        {
            material->SetTexture("u_NormalMap", std::make_shared<Texture>(directory + "/" + normalPath), 2);
        }
        material->SetFloat("u_MixValue", 0.0f);
        material->SetFloat("u_HasDiffuseMap", diffusePath.empty() ? 0.0f : 1.0f);
        material->SetFloat("u_HasSpecularMap", specularPath.empty() ? 0.0f : 1.0f);
        material->SetFloat("u_HasNormalMap", normalPath.empty() ? 0.0f : 1.0f);

        auto child = std::make_shared<GameObject>(diffusePath.empty() ? "Untextured" : diffusePath);
        child->SetMesh(std::make_shared<Mesh>(merged.Vertices, merged.Indices));
        child->SetMaterial(material);
        rootObject->AddChild(child);
    }

    return rootObject;
}

void ModelLoader::ProcessNodeForCache(aiNode* node, const aiScene* scene, std::vector<MeshData>& outMeshes, int depth)
{
    if (!node || depth > 64)
    {
        return;
    }

    for (unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        outMeshes.push_back(ProcessMesh(mesh, scene));
    }

    for (unsigned int i = 0; i < node->mNumChildren; i++)
    {
        ProcessNodeForCache(node->mChildren[i], scene, outMeshes, depth + 1);
    }
}

MeshData ModelLoader::ProcessMesh(aiMesh* mesh, const aiScene* scene)
{
    MeshData meshData;
    meshData.Name = (mesh->mName.length > 0) ? mesh->mName.C_Str() : "default_mesh";

    if (mesh->mMaterialIndex < scene->mNumMaterials)
    {
        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
        meshData.DiffuseTexture = GetTexturePath(material, aiTextureType_DIFFUSE);
        meshData.SpecularTexture = GetTexturePath(material, aiTextureType_SPECULAR);
        meshData.NormalTexture = GetTexturePath(material, aiTextureType_NORMALS);

        // OBJ files store normal maps as "map_Bump", which Assimp reports as a height map
        if (meshData.NormalTexture.empty())
        {
            meshData.NormalTexture = GetTexturePath(material, aiTextureType_HEIGHT);
        }
    }

    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex vertex;
        vertex.Position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
        vertex.Color = glm::vec3(1.0f);

        if (mesh->mTextureCoords[0])
        {
            vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
        }
        else
        {
            vertex.TexCoords = glm::vec2(0.0f, 0.0f);
        }

        if (mesh->HasNormals())
        {
            vertex.Normal = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
        }
        else
        {
            vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
        }

        if (mesh->HasTangentsAndBitangents())
        {
            vertex.Tangent = glm::vec3(mesh->mTangents[i].x, mesh->mTangents[i].y, mesh->mTangents[i].z);
            vertex.Bitangent = glm::vec3(mesh->mBitangents[i].x, mesh->mBitangents[i].y, mesh->mBitangents[i].z);
        }
        else
        {
            vertex.Tangent = glm::vec3(1.0f, 0.0f, 0.0f);
            vertex.Bitangent = glm::vec3(0.0f, 0.0f, 1.0f);
        }

        meshData.Vertices.push_back(vertex);
    }

    for (unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++)
        {
            meshData.Indices.push_back(face.mIndices[j]);
        }
    }

    return meshData;
}

std::string ModelLoader::GetTexturePath(aiMaterial* mat, aiTextureType type)
{
    if (mat->GetTextureCount(type) == 0)
    {
        return {};
    }

    aiString str;
    mat->GetTexture(type, 0, &str);

    std::string texPath = str.C_Str();
    if (texPath.rfind(".\\", 0) == 0 || texPath.rfind("./", 0) == 0)
    {
        texPath = texPath.substr(2);
    }

    return texPath;
}
