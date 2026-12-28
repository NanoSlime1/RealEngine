#pragma once

#include <memory>
#include <string>

class GameObject;
class Shader;
struct DirectionalLight;

// Next to imgui.ini, the build copies Content and would overwrite a file there
inline const char* SceneFilePath = "scene.txt";

std::shared_ptr<GameObject> CreateSceneObject(const std::string& source, const std::shared_ptr<Shader>& shader);

bool SaveScene(const std::string& path, GameObject& root, const DirectionalLight& sun);

std::string UniqueChildName(const GameObject& parent, const std::string& name, const GameObject* self = nullptr);

// Null when the target is the root or not in the tree
GameObject* FindParent(GameObject& node, const GameObject* target);
const GameObject* NextSibling(const GameObject& parent, const GameObject* child);

void MoveSceneObject(GameObject& root, const std::shared_ptr<GameObject>& object,
                     GameObject& newParent, std::string name, const GameObject* before);
void DeleteSceneFolder(GameObject& root, const std::shared_ptr<GameObject>& folder);

bool LoadScene(const std::string& path, GameObject& root, DirectionalLight& sun, const std::shared_ptr<Shader>& shader);
