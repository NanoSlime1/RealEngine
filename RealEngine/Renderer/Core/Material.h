#pragma once

#include <memory>
#include <unordered_map>
#include <string>
#include <glm/glm.hpp>

#include "Renderer/Core/Texture.h"
#include "Renderer/Shaders/Shader.h"

class Material
{
public:
    Material(std::shared_ptr<Shader> shader);
    ~Material() = default;

    void SetTexture(const std::string& samplerName, std::shared_ptr<Texture> texture, unsigned int slot);
    void SetFloat(const std::string& name, float value);
    void SetVector3(const std::string& name, const glm::vec3& value);
    void SetMatrix4(const std::string& name, const glm::mat4& value);

    void Bind() const;

    std::shared_ptr<Shader> GetShader() const { return m_Shader; }
    void SetShader(std::shared_ptr<Shader> shader) { m_Shader = shader; }

private:
    struct TextureSlot
    {
        std::shared_ptr<Texture> texture;
        unsigned int slot;
    };

    std::shared_ptr<Shader> m_Shader;
    std::unordered_map<std::string, TextureSlot> m_Textures;
    std::unordered_map<std::string, float> m_FloatUniforms;
    std::unordered_map<std::string, glm::vec3> m_Vec3Uniforms;
};