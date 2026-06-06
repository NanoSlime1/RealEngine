#include "GameObject.h"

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

void GameObject::Draw(const glm::mat4& view, const glm::mat4& projection, const glm::mat4& parentMatrix) const
{
    glm::mat4 currentMatrix = parentMatrix * transform.GetModelMatrix();

    if (m_Mesh && m_Material)
    {
        glm::mat4 mvp = projection * view * currentMatrix;
        
        m_Material->Bind();
        m_Material->SetMatrix4("u_MVP", mvp);

        m_Mesh->Draw();
    }
    
    for (const auto& child : m_Children)
    {
        if (child)
        {
            child->Draw(view, projection, currentMatrix);
        }
    }
}