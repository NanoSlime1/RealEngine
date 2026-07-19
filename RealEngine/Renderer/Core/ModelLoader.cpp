#include "ModelLoader.h"
#include "ModelCache.h"
#include "Utils/FileSystem.h"
#include <iostream>
#include <map>
#include "assimp/postprocess.h"

std::shared_ptr<GameObject> ModelLoader::LoadModel(const std::string& filePath, std::shared_ptr<Shader> defaultShader)
{
    size_t lastDot = filePath.find_last_of('.');
    std::string cachePath = (lastDot != std::string::npos) ? filePath.substr(0, lastDot) + ".rmodel" : filePath + ".rmodel";

    size_t lastSlash = filePath.find_last_of("/\\");
    std::string directory = (lastSlash != std::string::npos) ? filePath.substr(0, lastSlash) : ".";

    // Try loading from unified cache
    std::vector<MeshData> cachedMeshes;
    if (ModelCache::Exists(cachePath) && ModelCache::Load(cachePath, cachedMeshes) && !cachedMeshes.empty())
    {
        return BuildModel(cachedMeshes, directory, defaultShader);
    }

    // Fallback: Parse via Assimp
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        filePath,
        aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_CalcTangentSpace | aiProcess_GenSmoothNormals
    );

    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
    {
        std::cout << "[ERROR::ASSIMP] " << importer.GetErrorString() << std::endl;
        return nullptr;
    }

    std::vector<MeshData> meshesToCache;
    ProcessNodeForCache(scene->mRootNode, scene, meshesToCache);

    // Save all collected meshes into one unified .rmodel file
    ModelCache::Save(cachePath, meshesToCache);

    return BuildModel(meshesToCache, directory, defaultShader);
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

    std::map<std::string, MergedMesh> meshesByTexture;

    for (const auto& meshData : meshes)
    {
        MergedMesh& merged = meshesByTexture[meshData.DiffuseTexture];

        unsigned int vertexOffset = static_cast<unsigned int>(merged.Vertices.size());
        merged.Vertices.insert(merged.Vertices.end(), meshData.Vertices.begin(), meshData.Vertices.end());

        for (unsigned int index : meshData.Indices)
        {
            merged.Indices.push_back(index + vertexOffset);
        }
    }

    auto rootObject = std::make_shared<GameObject>("ModelRoot");

    for (const auto& [texturePath, merged] : meshesByTexture)
    {
        auto material = std::make_shared<Material>(defaultShader);
        if (!texturePath.empty())
        {
            auto texture = std::make_shared<Texture>(directory + "/" + texturePath);
            material->SetTexture("u_Texture1", texture, 0);
        }
        material->SetFloat("u_MixValue", 0.0f);

        auto child = std::make_shared<GameObject>(texturePath.empty() ? "Untextured" : texturePath);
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
        meshData.DiffuseTexture = GetDiffuseTexturePath(scene->mMaterials[mesh->mMaterialIndex]);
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

std::string ModelLoader::GetDiffuseTexturePath(aiMaterial* mat)
{
    if (mat->GetTextureCount(aiTextureType_DIFFUSE) == 0)
    {
        return {};
    }

    aiString str;
    mat->GetTexture(aiTextureType_DIFFUSE, 0, &str);

    std::string texPath = str.C_Str();
    if (texPath.rfind(".\\", 0) == 0 || texPath.rfind("./", 0) == 0)
    {
        texPath = texPath.substr(2);
    }

    return texPath;
}
