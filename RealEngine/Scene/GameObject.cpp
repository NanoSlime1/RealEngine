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

void GameObject::Draw(const glm::mat4& view, const glm::mat4& projection, const glm::mat4& parentMatrix) const
{
    glm::mat4 currentMatrix = parentMatrix * transform.GetModelMatrix();

    if (m_Mesh && m_Material)
    {
        glm::mat4 mvp = projection * view * currentMatrix;
        
        // Camera position is the translation part of the inverse view matrix
        glm::vec3 cameraPosition = glm::vec3(glm::inverse(view)[3]);

        m_Material->Bind();
        m_Material->SetMatrix4("u_MVP", mvp);
        m_Material->SetMatrix4("u_Model", currentMatrix);
        m_Material->GetShader()->SetVec3("u_ViewPos", cameraPosition);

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