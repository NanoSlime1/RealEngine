#pragma once

#include <string>
#include <vector>
#include <memory>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include "Material.h"
#include "ModelCache.h"
#include "Scene/GameObject.h"

class ModelLoader
{
public:
    static std::shared_ptr<GameObject> LoadModel(
        const std::string& filePath, 
        std::shared_ptr<Shader> defaultShader,
        bool flipUVs = true
    );

private:
    static MeshData ProcessMesh(aiMesh* mesh, const aiScene* scene);
    static void ProcessNodeForCache(aiNode* node, const aiScene* scene, std::vector<MeshData>& outMeshes, int depth = 0);
    static std::string GetTexturePath(aiMaterial* mat, aiTextureType type);
    
    static std::shared_ptr<GameObject> BuildModel(
        const std::vector<MeshData>& meshes,
        const std::string& directory,
        std::shared_ptr<Shader> defaultShader
    );
};