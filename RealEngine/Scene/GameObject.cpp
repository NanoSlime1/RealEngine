#include "GameObject.h"

#include <algorithm>

GameObject::GameObject(const std::string& name)
    : m_Name(name)
{
}

void GameObject::AddChild(std::shared_ptr<GameObject> child)
{
    if (child)
    {
        m_Children.push_back(child);
    }
}

void GameObject::InsertChild(std::shared_ptr<GameObject> child, const GameObject* before)
{
    if (child)
    {
        auto position = std::ranges::find_if(m_Children,
            [before](const std::shared_ptr<GameObject>& item) { return item.get() == before; });
        m_Children.insert(position, child);
    }
}

void GameObject::RemoveChild(const GameObject* child)
{
    std::erase_if(m_Children, [child](const std::shared_ptr<GameObject>& item) { return item.get() == child; });
}

void GameObject::Update(float deltaTime)
{
    for (const auto& child : m_Children)
    {
        if (child)
        {
            child->Update(deltaTime);
        }
    }
}

void GameObject::DrawDepth(const Shader& depthShader, const glm::mat4& lightViewProjection, const glm::mat4& parentMatrix) const
{
    glm::mat4 currentMatrix = parentMatrix * transform.GetModelMatrix();

    if (m_Mesh)
    {
        depthShader.SetMat4("u_LightSpaceMVP", lightViewProjection * currentMatrix);
        m_Mesh->Draw();
    }

    for (const auto& child : m_Children)
    {
        if (child)
        {
            child->DrawDepth(depthShader, lightViewProjection, currentMatrix);
        }
    }
}