#include "Material.h"

Material::Material(std::shared_ptr<Shader> shader)
    : m_Shader(shader)
{
}

void Material::SetTexture(const std::string& samplerName, std::shared_ptr<Texture> texture, unsigned int slot)
{
    m_Textures[samplerName] = { texture, slot };
}

void Material::SetFloat(const std::string& name, float value)
{
    m_FloatUniforms[name] = value;
}

void Material::SetVector3(const std::string& name, const glm::vec3& value)
{
    m_Vec3Uniforms[name] = value;
}

void Material::SetMatrix4(const std::string& name, const glm::mat4& value)
{
    if (m_Shader)
    {
        m_Shader->Use();
        m_Shader->SetMat4(name, value);
    }
}

void Material::Bind() const
{
    if (!m_Shader)
        return;

    m_Shader->Use();

    // Bind all associated textures to their specified slots and set shader uniforms
    for (const auto& [samplerName, texSlot] : m_Textures)
    {
        if (texSlot.texture)
        {
            texSlot.texture->Bind(texSlot.slot);
            m_Shader->SetInt(samplerName, static_cast<int>(texSlot.slot));
        }
    }

    // Set registered float uniforms
    for (const auto& [name, value] : m_FloatUniforms)
    {
        m_Shader->SetFloat(name, value);
    }

    // Set registered Vec3 uniforms
    for (const auto& [name, value] : m_Vec3Uniforms)
    {
        m_Shader->SetVec3(name, value);
    }
}