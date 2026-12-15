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
    glEnable(GL_MULTISAMPLE);

    m_DefaultShader = LoadShader("default.vert", "default.frag");

    m_GizmoShader = LoadShader("gizmo.vert", "gizmo.frag");
    m_SphereMesh = Primitives::CreateSphere();

    m_ShadowDepthShader = LoadShader("shadow_depth.vert", "shadow_depth.frag");
    m_ShadowMap = std::make_unique<ShadowMap>(2048);

    m_InstancedShader = LoadShader("instanced.vert", "default.frag");
    m_ShadowDepthInstancedShader = LoadShader("shadow_depth_instanced.vert", "shadow_depth.frag");
    m_InstanceSSBO = std::make_unique<ShaderStorageBuffer>();
}

void Renderer::Render(const Camera& camera, const Window& window, const GameObject& sceneRoot,
                      ECS::EntityManager& entityManager, const DirectionalLight& sun, const PointLight& pointLight)
{
    glm::vec3 lightDirection = glm::length(sun.Direction) > 0.0001f
        ? glm::normalize(sun.Direction)
        : glm::vec3(0.0f, -1.0f, 0.0f);

    CollectInstances(entityManager);

    // Shadow pass
    glm::mat4 lightSpaceMatrix = ComputeLightSpaceMatrix(lightDirection, camera);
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

        shader->SetInt("u_DynamicLightCount", static_cast<int>(m_DynamicLights.size()));
        for (int i = 0; i < static_cast<int>(m_DynamicLights.size()); ++i)
        {
            const PointLight& light = m_DynamicLights[i];
            std::string index = "[" + std::to_string(i) + "]";
            shader->SetVec3("u_DynamicLightPositions" + index, light.Position);
            shader->SetVec3("u_DynamicLightColors" + index, light.Color * light.Intensity);
            shader->SetFloat("u_DynamicLightRadii" + index, glm::max(light.Radius, 0.001f));
        }
    }

    sceneRoot.Draw(view, projection);

    for (const InstanceBatch& batch : m_Batches)
    {
        batch.MaterialPtr->Bind();

        Shader& shader = *batch.MaterialPtr->GetShader();
        shader.SetMat4("u_ViewProjection", projection * view);
        shader.SetVec3("u_ViewPos", camera.Position);
        shader.SetInt("u_InstanceOffset", static_cast<int>(batch.StartIndexInSSBO));

        batch.MeshPtr->DrawInstanced(batch.Count);
    }

    RenderGizmos(pointLight, projection * view);

    m_DynamicLights.clear();
}

void Renderer::AddPointLight(const PointLight& light)
{
    if (static_cast<int>(m_DynamicLights.size()) < MaxDynamicLights)
    {
        m_DynamicLights.push_back(light);
    }
}

void Renderer::CollectInstances(ECS::EntityManager& entityManager)
{
    for (auto& [key, matrices] : m_MatricesByBatch)
    {
        matrices.clear();
    }

    entityManager.ForEach<Transform, MeshRenderer>([&](Transform& transform, MeshRenderer& renderer)
    {
        m_MatricesByBatch[{ renderer.MeshPtr, renderer.MaterialPtr }].push_back(transform.GetModelMatrix());
    });

    // All batches in one buffer, each one knows where it starts
    m_InstanceMatrices.clear();
    m_Batches.clear();
    for (const auto& [key, matrices] : m_MatricesByBatch)
    {
        if (matrices.empty())
        {
            continue;
        }

        InstanceBatch batch;
        batch.MeshPtr = key.first;
        batch.MaterialPtr = key.second;
        batch.StartIndexInSSBO = static_cast<unsigned int>(m_InstanceMatrices.size());
        batch.Count = static_cast<unsigned int>(matrices.size());
        m_Batches.push_back(batch);

        m_InstanceMatrices.insert(m_InstanceMatrices.end(), matrices.begin(), matrices.end());
    }

    m_InstanceSSBO->SetData(m_InstanceMatrices.data(), m_InstanceMatrices.size() * sizeof(glm::mat4));
    m_InstanceSSBO->Bind(0);
}

void Renderer::RenderShadowMap(const GameObject& sceneRoot, const glm::mat4& lightSpaceMatrix)
{
    m_ShadowMap->BeginRender();
    m_ShadowDepthShader->Use();
    sceneRoot.DrawDepth(*m_ShadowDepthShader, lightSpaceMatrix);

    m_ShadowDepthInstancedShader->Use();
    m_ShadowDepthInstancedShader->SetMat4("u_LightSpaceMatrix", lightSpaceMatrix);
    for (const InstanceBatch& batch : m_Batches)
    {
        m_ShadowDepthInstancedShader->SetInt("u_InstanceOffset", static_cast<int>(batch.StartIndexInSSBO));
        batch.MeshPtr->DrawInstanced(batch.Count);
    }

    m_ShadowMap->EndRender();
}

glm::mat4 Renderer::ComputeLightSpaceMatrix(const glm::vec3& lightDirection, const Camera& camera) const
{
    constexpr float halfSize = 20.0f;
    constexpr float distance = 30.0f;

    // The box follows the point where the camera looks at the ground
    glm::vec3 center = camera.Position;
    if (camera.Front.y < -0.01f)
    {
        center += camera.Front * (-camera.Position.y / camera.Front.y);
    }

    glm::vec3 up = std::abs(lightDirection.y) > 0.99f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

    glm::mat4 lightView = glm::lookAt(center - lightDirection * distance, center, up);
    glm::mat4 lightProjection = glm::ortho(-halfSize, halfSize, -halfSize, halfSize, 0.1f, distance * 2.0f);

    // Move the box only in whole texels, otherwise shadow edges shimmer while it moves
    glm::vec4 origin = lightProjection * lightView * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    float texelsPerUnit = m_ShadowMap->GetSize() * 0.5f;
    glm::vec2 originInTexels = glm::vec2(origin) * texelsPerUnit;
    glm::vec2 offset = (glm::round(originInTexels) - originInTexels) / texelsPerUnit;
    lightProjection[3][0] += offset.x;
    lightProjection[3][1] += offset.y;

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
