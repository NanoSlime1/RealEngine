#pragma once

#include <memory>
#include <vector>
#include <glm/glm.hpp>

#include "Core/Camera.h"
#include "Core/Window.h"
#include "ECS/EntityManager.h"
#include "Renderer/Buffers/ShaderStorageBuffer.h"
#include "Renderer/Core/Material.h"
#include "Renderer/Core/Mesh.h"
#include "Renderer/Core/ShadowMap.h"
#include "Renderer/Shaders/Shader.h"
#include "Scene/DirectionalLight.h"
#include "Scene/GameObject.h"
#include "Scene/PointLight.h"

class Renderer
{
public:
    Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void Render(const Camera& camera, const Window& window, const GameObject& sceneRoot,
                ECS::EntityManager& entityManager, const DirectionalLight& sun, const PointLight& pointLight);

    std::shared_ptr<Shader> GetDefaultShader() const { return m_DefaultShader; }
    std::shared_ptr<Shader> GetInstancedShader() const { return m_InstancedShader; }

private:
    void CollectInstances(ECS::EntityManager& entityManager);
    void RenderShadowMap(const GameObject& sceneRoot, const glm::mat4& lightSpaceMatrix);
    void RenderGizmos(const PointLight& pointLight, const glm::mat4& viewProjection);
    glm::mat4 ComputeLightSpaceMatrix(const glm::vec3& lightDirection) const;

private:
    std::shared_ptr<Shader> m_DefaultShader;

    std::shared_ptr<Shader> m_GizmoShader;
    std::shared_ptr<Mesh> m_SphereMesh;

    std::shared_ptr<Shader> m_ShadowDepthShader;
    std::unique_ptr<ShadowMap> m_ShadowMap;

    std::shared_ptr<Shader> m_InstancedShader;
    std::shared_ptr<Shader> m_ShadowDepthInstancedShader;
    std::unique_ptr<ShaderStorageBuffer> m_InstanceBuffer;

    std::vector<glm::mat4> m_InstanceMatrices;

    Mesh* m_InstanceMesh = nullptr;
    Material* m_InstanceMaterial = nullptr;
};
