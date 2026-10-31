#pragma once

#include <string>
#include <vector>
#include <memory>
#include "Renderer/Core/Mesh.h"
#include "Renderer/Core/Material.h"
#include "Renderer/Core/Transform.h"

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

    void AddChild(std::shared_ptr<GameObject> child);
    const std::vector<std::shared_ptr<GameObject>>& GetChildren() const { return m_Children; }

    // Called every frame, like AActor::Tick. Overrides should call GameObject::Update to update children
    virtual void Update(float deltaTime);

    void Draw(const glm::mat4& view, const glm::mat4& projection, const glm::mat4& parentMatrix = glm::mat4(1.0f)) const;

    // For the shadow pass
    void DrawDepth(const Shader& depthShader, const glm::mat4& lightViewProjection, const glm::mat4& parentMatrix = glm::mat4(1.0f)) const;

public:
    Transform transform;

private:
    std::string m_Name;
    std::shared_ptr<Mesh> m_Mesh;
    std::shared_ptr<Material> m_Material;
    
    std::vector<std::shared_ptr<GameObject>> m_Children;
};