#include "SceneFile.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

#include "Core/Utils/FileSystem.h"
#include "Renderer/Core/ModelLoader.h"
#include "Renderer/Core/Primitives.h"
#include "Scene/DirectionalLight.h"
#include "Scene/GameObject.h"

static void CollectObjects(GameObject& node, const std::string& path, std::map<std::string, GameObject*>& objects)
{
    // Siblings can share a name, the number keeps their keys apart
    std::string key = path;
    for (int i = 2; objects.count(key); i++)
    {
        key = path + "#" + std::to_string(i);
    }
    objects[key] = &node;

    for (const auto& child : node.GetChildren())
    {
        CollectObjects(*child, key + "/" + child->GetName(), objects);
    }
}

static std::ostream& operator<<(std::ostream& stream, const glm::vec3& value)
{
    return stream << value.x << ' ' << value.y << ' ' << value.z;
}

static std::istream& operator>>(std::istream& stream, glm::vec3& value)
{
    return stream >> value.x >> value.y >> value.z;
}

std::shared_ptr<GameObject> CreateSceneObject(const std::string& source, const std::shared_ptr<Shader>& shader)
{
    std::shared_ptr<GameObject> object;

    if (source.starts_with("model "))
    {
        const std::string file = source.substr(6);
        // The same choice as in the game code, the mini characters have their textures the other way up
        const bool flipUVs = !file.starts_with("MiniCharacters/");
        object = ModelLoader::LoadModel(FileSystem::GetModelPath(file), shader, flipUVs);
    }
    else if (source == "sphere" || source == "plane")
    {
        const glm::vec3 color(0.6f);
        object = std::make_shared<GameObject>();
        object->SetMesh(source == "sphere" ? Primitives::CreateSphere(color) : Primitives::CreatePlane(2.0f, color));

        // The shader is shared, so the flags of the previous material have to be turned off
        auto material = std::make_shared<Material>(shader);
        material->SetFloat("u_MixValue", 0.0f);
        material->SetFloat("u_HasDiffuseMap", 0.0f);
        material->SetFloat("u_HasSpecularMap", 0.0f);
        material->SetFloat("u_HasNormalMap", 0.0f);
        object->SetMaterial(material);
    }

    else if (source == "light")
    {
        object = std::make_shared<GameObject>();
        object->SetLight(std::make_shared<PointLight>());
        // It appears high in front of the camera and still has to reach the floor
        object->GetLight()->Radius = 8.0f;
    }

    if (object)
    {
        object->SetSource(source);
    }
    return object;
}

bool SaveScene(const std::string& path, GameObject& root, const DirectionalLight& sun)
{
    std::map<std::string, GameObject*> objects;
    CollectObjects(root, root.GetName(), objects);

    // Written aside first, so a failed save keeps the old file
    const std::string temporaryPath = path + ".tmp";
    std::ofstream file(temporaryPath);

    file << "sun " << sun.Direction << "  " << sun.Color << "  " << sun.Intensity << '\n';
    for (const auto& [name, object] : objects)
    {
        const Transform& transform = object->GetTransform();
        file << "object " << std::quoted(name) << "  " << transform.Position << "  " << transform.Rotation
             << "  " << transform.Scale;
        if (!object->GetSource().empty())
        {
            file << "  " << std::quoted(object->GetSource());
        }
        file << '\n';

        if (std::shared_ptr<PointLight> light = object->GetLight())
        {
            file << "light " << light->Color << "  " << light->Intensity << "  " << light->Radius << '\n';
        }
    }
    file.close();

    std::error_code error;
    if (file)
    {
        std::filesystem::rename(temporaryPath, path, error);
    }
    if (!file || error)
    {
        std::cerr << "Failed to save the scene: " << path << std::endl;
        return false;
    }

    std::cout << "Scene saved: " << std::filesystem::absolute(path).string() << std::endl;
    return true;
}

bool LoadScene(const std::string& path, GameObject& root, DirectionalLight& sun, const std::shared_ptr<Shader>& shader)
{
    std::ifstream file(path);
    if (!file)
    {
        return false;
    }

    // Added after the last save, or about to be made again from the file
    const std::vector<std::shared_ptr<GameObject>> children = root.GetChildren();
    for (const auto& child : children)
    {
        if (!child->GetSource().empty())
        {
            root.RemoveChild(child.get());
        }
    }

    std::map<std::string, GameObject*> objects;
    CollectObjects(root, root.GetName(), objects);

    GameObject* object = nullptr;
    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream stream(line);
        std::string type;
        stream >> type;

        // A broken line is skipped as a whole
        if (type == "sun")
        {
            DirectionalLight loaded = sun;
            if (stream >> loaded.Direction >> loaded.Color >> loaded.Intensity)
            {
                sun = loaded;
            }
        }
        else if (type == "object")
        {
            std::string name;
            Transform loaded;
            const bool isValid = static_cast<bool>(
                stream >> std::quoted(name) >> loaded.Position >> loaded.Rotation >> loaded.Scale);
            std::string source;
            stream >> std::quoted(source);

            auto found = objects.find(name);
            object = found != objects.end() ? found->second : nullptr;

            const size_t slash = name.find_last_of('/');
            if (isValid && !object && !source.empty() && slash != std::string::npos)
            {
                auto parent = objects.find(name.substr(0, slash));
                std::shared_ptr<GameObject> created = CreateSceneObject(source, shader);
                if (parent != objects.end() && created)
                {
                    created->SetName(name.substr(slash + 1));
                    parent->second->AddChild(created);
                    CollectObjects(*created, name, objects);
                    object = created.get();
                }
            }

            if (isValid && object)
            {
                object->GetTransform() = loaded;
            }
        }
        else if (type == "light" && object && object->GetLight())
        {
            PointLight loaded = *object->GetLight();
            if (stream >> loaded.Color >> loaded.Intensity >> loaded.Radius)
            {
                *object->GetLight() = loaded;
            }
        }
    }

    return true;
}
