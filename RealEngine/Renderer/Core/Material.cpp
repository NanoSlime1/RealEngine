#include "Material.h"

Material::Material(std::shared_ptr<Shader> shader)
    : m_Shader(shader)
{
    // Uniforms stay set between draws, so reset the rarely used ones
    m_Vec3Uniforms["u_Emissive"] = glm::vec3(0.0f);
    m_FloatUniforms["u_IsTerrain"] = 0.0f;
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

void Material::Bind(const Shader& shader) const
{
    shader.Use();

    for (const auto& [samplerName, texSlot] : m_Textures)
    {
        if (texSlot.texture)
        {
            texSlot.texture->Bind(texSlot.slot);
            shader.SetInt(samplerName, static_cast<int>(texSlot.slot));
        }
    }

    for (const auto& [name, value] : m_FloatUniforms)
    {
        shader.SetFloat(name, value);
    }

    for (const auto& [name, value] : m_Vec3Uniforms)
    {
        shader.SetVec3(name, value);
    }
}