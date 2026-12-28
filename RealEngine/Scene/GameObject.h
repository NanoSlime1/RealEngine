#pragma once

#include <string>
#include <vector>
#include <memory>
#include "Renderer/Core/Mesh.h"
#include "Renderer/Core/Material.h"
#include "Renderer/Core/Transform.h"
#include "Scene/PointLight.h"

class GameObject
{
public:
    GameObject(const std::string& name = "GameObject");
    virtual ~GameObject() = default;

    const std::string& GetName() const { return m_Name; }
    void SetName(const std::string& name) { m_Name = name; }

    Transform& GetTransform() { return transform; }
    const Transform& GetTransform() const { return transform; }

    void SetMesh(std::shared_ptr<Mesh> mesh) { m_Mesh = mesh; }
    std::shared_ptr<Mesh> GetMesh() const { return m_Mesh; }

    void SetMaterial(std::shared_ptr<Material> material) { m_Material = material; } 
    std::shared_ptr<Material> GetMaterial() const { return m_Material; }

    // Its Position is ignored, the light sits where the object is
    void SetLight(std::shared_ptr<PointLight> light) { m_Light = light; }
    std::shared_ptr<PointLight> GetLight() const { return m_Light; }

    // How the editor made the object, like "sphere". Empty for objects made by code
    void SetSource(const std::string& source) { m_Source = source; }
    const std::string& GetSource() const { return m_Source; }

    void AddChild(std::shared_ptr<GameObject> child);
    // Before the given child, at the end when it is null
    void InsertChild(std::shared_ptr<GameObject> child, const GameObject* before);
    void RemoveChild(const GameObject* child);
    const std::vector<std::shared_ptr<GameObject>>& GetChildren() const { return m_Children; }

    // Called every frame, like AActor::Tick. Overrides should call GameObject::Update to update children
    virtual void Update(float deltaTime);

    // For the selection mask, everything else is drawn instanced by the Renderer
    void DrawDepth(const Shader& depthShader, const glm::mat4& lightViewProjection, const glm::mat4& parentMatrix = glm::mat4(1.0f)) const;
    
    Transform transform;

private:
    std::string m_Name;
    std::string m_Source;
    std::shared_ptr<Mesh> m_Mesh;
    std::shared_ptr<Material> m_Material;
    std::shared_ptr<PointLight> m_Light;
    
    std::vector<std::shared_ptr<GameObject>> m_Children;
};