#include <glad/glad.h>
#include "Renderer.h"

#include <string>
#include <glm/gtc/matrix_transform.hpp>

#include "Core/Utils/FileSystem.h"
#include "Renderer/Core/Primitives.h"
#include "Scene/Components.h"

namespace
{
    std::shared_ptr<Shader> LoadShader(const std::string& vertexFile, const std::string& fragmentFile)
    {
        return std::make_shared<Shader>(
            FileSystem::GetShaderPath(vertexFile).c_str(),
            FileSystem::GetShaderPath(fragmentFile).c_str()
        );
    }
}

Renderer::Renderer()
{
    glEnable(GL_DEPTH_TEST);

    m_DefaultShader = LoadShader("default.vert", "default.frag");

    m_GizmoShader = LoadShader("gizmo.vert", "gizmo.frag");
    m_SphereMesh = Primitives::CreateSphere();

    m_ShadowDepthShader = LoadShader("shadow_depth.vert", "shadow_depth.frag");
    m_ShadowMap = std::make_unique<ShadowMap>(2048);

    m_InstancedShader = LoadShader("instanced.vert", "default.frag");
    m_ShadowDepthInstancedShader = LoadShader("shadow_depth_instanced.vert", "shadow_depth.frag");
    m_InstanceBuffer = std::make_unique<ShaderStorageBuffer>();
}

void Renderer::Render(const Camera& camera, const Window& window, const GameObject& sceneRoot,
                      ECS::EntityManager& entityManager, const DirectionalLight& sun, const PointLight& pointLight)
{
    glm::vec3 lightDirection = glm::length(sun.Direction) > 0.0001f
        ? glm::normalize(sun.Direction)
        : glm::vec3(0.0f, -1.0f, 0.0f);

    CollectInstances(entityManager);

    // Shadow pass
    glm::mat4 lightSpaceMatrix = ComputeLightSpaceMatrix(lightDirection);
    RenderShadowMap(sceneRoot, lightSpaceMatrix);

    // Main pass
    glViewport(0, 0, window.GetWidth(), window.GetHeight());
    glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(window.GetAspectRatio());

    // Slots 0-2 are used by material textures
    constexpr unsigned int shadowMapSlot = 3;
    m_ShadowMap->BindTexture(shadowMapSlot);

    // Both shaders use default.frag, so both need the same lighting uniforms
    for (Shader* shader : { m_DefaultShader.get(), m_InstancedShader.get() })
    {
        shader->Use();
        shader->SetInt("u_ShadowMap", shadowMapSlot);
        shader->SetMat4("u_LightSpaceMatrix", lightSpaceMatrix);

        shader->SetVec3("u_LightDirection", lightDirection);
        shader->SetVec3("u_LightColor", sun.Color * sun.Intensity);

        shader->SetVec3("u_PointLightPosition", pointLight.Position);
        shader->SetVec3("u_PointLightColor", pointLight.Color * pointLight.Intensity);
        shader->SetFloat("u_PointLightRadius", glm::max(pointLight.Radius, 0.001f));
    }

    sceneRoot.Draw(view, projection);

    const unsigned int instanceCount = static_cast<unsigned int>(m_InstanceMatrices.size());
    if (instanceCount > 0)
    {
        m_InstanceMaterial->Bind();
        m_InstancedShader->SetMat4("u_ViewProjection", projection * view);
        m_InstancedShader->SetVec3("u_ViewPos", camera.Position);
        m_InstanceMesh->DrawInstanced(instanceCount);
    }

    RenderGizmos(pointLight, projection * view);
}

void Renderer::CollectInstances(ECS::EntityManager& entityManager)
{
    m_InstanceMatrices.clear();
    entityManager.ForEach<Transform, MeshRenderer>([&](Transform& transform, MeshRenderer& renderer)
    {
        m_InstanceMatrices.push_back(transform.GetModelMatrix());
        m_InstanceMesh = renderer.MeshPtr;
        m_InstanceMaterial = renderer.MaterialPtr;
    });

    m_InstanceBuffer->SetData(m_InstanceMatrices.data(), m_InstanceMatrices.size() * sizeof(glm::mat4));
    m_InstanceBuffer->Bind(0);
}

void Renderer::RenderShadowMap(const GameObject& sceneRoot, const glm::mat4& lightSpaceMatrix)
{
    m_ShadowMap->BeginRender();
    m_ShadowDepthShader->Use();
    sceneRoot.DrawDepth(*m_ShadowDepthShader, lightSpaceMatrix);

    if (!m_InstanceMatrices.empty())
    {
        m_ShadowDepthInstancedShader->Use();
        m_ShadowDepthInstancedShader->SetMat4("u_LightSpaceMatrix", lightSpaceMatrix);
        m_InstanceMesh->DrawInstanced(static_cast<unsigned int>(m_InstanceMatrices.size()));
    }

    m_ShadowMap->EndRender();
}

glm::mat4 Renderer::ComputeLightSpaceMatrix(const glm::vec3& lightDirection) const
{
    // Orthographic box around the scene, sized by hand for now
    constexpr float halfSize = 6.0f;
    constexpr float distance = 15.0f;
    const glm::vec3 center(0.0f, 0.5f, -1.0f);

    glm::vec3 up = std::abs(lightDirection.y) > 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

    glm::mat4 lightView = glm::lookAt(center - lightDirection * distance, center, up);
    glm::mat4 lightProjection = glm::ortho(-halfSize, halfSize, -halfSize, halfSize, 0.1f, distance * 2.0f);
    return lightProjection * lightView;
}

void Renderer::RenderGizmos(const PointLight& pointLight, const glm::mat4& viewProjection)
{
    constexpr float gizmoSize = 0.08f;

    glm::mat4 model = glm::translate(glm::mat4(1.0f), pointLight.Position);
    model = glm::scale(model, glm::vec3(gizmoSize));

    m_GizmoShader->Use();
    m_GizmoShader->SetMat4("u_MVP", viewProjection * model);
    m_GizmoShader->SetVec3("u_Color", pointLight.Color);
    m_SphereMesh->Draw();
}
