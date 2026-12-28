#pragma once

#include <memory>
#include <string>

class GameObject;
class Shader;
struct DirectionalLight;

// Next to imgui.ini, the build copies Content and would overwrite a file there
inline const char* SceneFilePath = "scene.txt";

// source is "sphere", "plane", "light" or "model <path inside Content/Models>", null if it can't be made
std::shared_ptr<GameObject> CreateSceneObject(const std::string& source, const std::shared_ptr<Shader>& shader);

bool SaveScene(const std::string& path, GameObject& root, const DirectionalLight& sun);

// Objects are found by their names, the ones added in the editor are made again
bool LoadScene(const std::string& path, GameObject& root, DirectionalLight& sun, const std::shared_ptr<Shader>& shader);
