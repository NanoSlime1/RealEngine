#include <algorithm>
#include <glad/glad.h>
#include "Renderer.h"

#include <string>
#include <glm/gtc/matrix_transform.hpp>

#include "Core/Utils/FileSystem.h"
#include "Renderer/Core/Primitives.h"
#include "Core/Profiler.h"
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

static glm::vec3 GetViewCenter(const Camera& camera)
{
    glm::vec3 center = camera.Position;
    if (camera.Front.y < -0.01f)
    {
        center += camera.Front * (-camera.Position.y / camera.Front.y);
    }
    return center;
}

Renderer::Renderer()
{
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    m_DefaultShader = LoadShader("default.vert", "default.frag");
    
    m_MaskShader = LoadShader("shadow_depth.vert", "gizmo.frag");
    m_GizmoShader = LoadShader("gizmo.vert", "gizmo.frag");
    m_SphereMesh = Primitives::CreateSphere();

    m_ShadowMap = std::make_unique<ShadowMap>(2048);

    // Real size is set every frame from the window
    constexpr int msaaSamples = 4;
    m_MultisampleFramebuffer = std::make_unique<Framebuffer>(1, 1, msaaSamples);
    m_SceneFramebuffer = std::make_unique<Framebuffer>(1, 1);
    m_MaskMultisampleFramebuffer = std::make_unique<Framebuffer>(1, 1, msaaSamples);
    m_MaskFramebuffer = std::make_unique<Framebuffer>(1, 1);
    m_PostShader = LoadShader("post.vert", "post.frag");

    m_BloomFramebuffers[0] = std::make_unique<Framebuffer>(1, 1);
    m_BloomFramebuffers[1] = std::make_unique<Framebuffer>(1, 1);
    m_BloomBrightShader = LoadShader("post.vert", "bloom_bright.frag");
    m_BloomBlurShader = LoadShader("post.vert", "bloom_blur.frag");

    m_InstancedShader = LoadShader("instanced.vert", "default.frag");
    m_ShadowDepthInstancedShader = LoadShader("shadow_depth_instanced.vert", "shadow_depth.frag");
    m_InstanceSSBO = std::make_unique<ShaderStorageBuffer>();
    m_InstanceFlashSSBO = std::make_unique<ShaderStorageBuffer>();
}

void Renderer::Render(const Camera& camera, const Window& window, const GameObject& sceneRoot,
                      ECS::EntityManager& entityManager, const DirectionalLight& sun)
{
    glm::vec3 lightDirection = glm::length(sun.Direction) > 0.0001f
        ? glm::normalize(sun.Direction)
        : glm::vec3(0.0f, -1.0f, 0.0f);

    m_GpuProfiler.BeginFrame();

    {
        PROFILE_SCOPE("Collect Instances");
        CollectInstances(sceneRoot, entityManager);
    }

    glm::mat4 lightSpaceMatrix = ComputeLightSpaceMatrix(lightDirection, camera);
    {
        PROFILE_SCOPE("Shadow Pass");
        GpuPassScope gpuPass(m_GpuProfiler, "Shadow Pass");
        RenderShadowMap(lightSpaceMatrix);
    }

    {
        PROFILE_SCOPE("Scene Pass");
        GpuPassScope gpuPass(m_GpuProfiler, "Scene Pass");
        RenderScenePass(camera, window, sceneRoot, sun, lightDirection, lightSpaceMatrix);
    }

    // The fullscreen passes cover every pixel, depth would only get in the way
    glDisable(GL_DEPTH_TEST);
    {
        PROFILE_SCOPE("Bloom");
        GpuPassScope gpuPass(m_GpuProfiler, "Bloom");
        RenderBloom();
    }
    {
        PROFILE_SCOPE("Post Process");
        GpuPassScope gpuPass(m_GpuProfiler, "Post Process");

        // Back to the window
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, window.GetWidth(), window.GetHeight());
        RenderPostProcess();
    }
    glEnable(GL_DEPTH_TEST);

    m_DynamicLights.clear();
}

void Renderer::RenderScenePass(const Camera& camera, const Window& window, const GameObject& sceneRoot,
                               const DirectionalLight& sun,
                               const glm::vec3& lightDirection, const glm::mat4& lightSpaceMatrix)
{
    m_MultisampleFramebuffer->Resize(window.GetWidth(), window.GetHeight());
    m_SceneFramebuffer->Resize(window.GetWidth(), window.GetHeight());
    m_MaskMultisampleFramebuffer->Resize(window.GetWidth(), window.GetHeight());
    m_MaskFramebuffer->Resize(window.GetWidth(), window.GetHeight());
    
    m_MultisampleFramebuffer->Bind();
    
    // Linear value, gamma in post.frag brightens it a lot
    glClearColor(0.01f, 0.01f, 0.013f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 projection = camera.GetProjectionMatrix(window.GetAspectRatio());

    // Slots 0-2 are used by material textures
    constexpr unsigned int shadowMapSlot = 3;
    m_ShadowMap->BindTexture(shadowMapSlot);

    // Lamps far from the view are skipped, and some slots stay free for bullets and flashes
    constexpr int reservedForDynamic = 8;
    const int reserved = std::min(static_cast<int>(m_DynamicLights.size()), reservedForDynamic);
    const int lampCount = std::min(static_cast<int>(m_Lamps.size()), MaxDynamicLights - reserved);

    const glm::vec3 viewCenter = GetViewCenter(camera);
    std::partial_sort(m_Lamps.begin(), m_Lamps.begin() + lampCount, m_Lamps.end(),
        [&viewCenter](const PointLight& a, const PointLight& b)
        {
            return glm::distance(a.Position, viewCenter) - a.Radius < glm::distance(b.Position, viewCenter) - b.Radius;
        });

    std::vector<PointLight> lights(m_Lamps.begin(), m_Lamps.begin() + lampCount);
    lights.insert(lights.end(), m_DynamicLights.begin(), m_DynamicLights.end());
    if (lights.size() > MaxDynamicLights)
    {
        lights.resize(MaxDynamicLights);
    }

    Shader* shader = m_InstancedShader.get();
    shader->Use();
    shader->SetInt("u_ShadowMap", shadowMapSlot);
    shader->SetMat4("u_LightSpaceMatrix", lightSpaceMatrix);

    shader->SetVec3("u_LightDirection", lightDirection);
    shader->SetVec3("u_LightColor", sun.Color * sun.Intensity);

    shader->SetInt("u_DynamicLightCount", static_cast<int>(lights.size()));
    for (int i = 0; i < static_cast<int>(lights.size()); ++i)
    {
        const PointLight& light = lights[i];
        std::string index = "[" + std::to_string(i) + "]";
        shader->SetVec3("u_DynamicLightPositions" + index, light.Position);
        shader->SetVec3("u_DynamicLightColors" + index, light.Color * light.Intensity);
        shader->SetFloat("u_DynamicLightRadii" + index, glm::max(light.Radius, 0.001f));
    }

    for (const InstanceBatch& batch : m_Batches)
    {
        batch.MaterialPtr->Bind(*shader);

        shader->SetMat4("u_ViewProjection", projection * view);
        shader->SetVec3("u_ViewPos", camera.Position);
        shader->SetInt("u_InstanceOffset", static_cast<int>(batch.StartIndexInSSBO));

        batch.MeshPtr->DrawInstanced(batch.Count);
    }

    if (m_Settings.ShowLightMarkers)
    {
        RenderGizmos(m_Lamps, projection * view);
    }

    m_MultisampleFramebuffer->ResolveTo(*m_SceneFramebuffer);
    
    RenderMask(sceneRoot, projection * view);
}

void Renderer::RenderBloom()
{
    // Half size: cheaper, and the blur reaches twice as far
    int width = m_SceneFramebuffer->GetWidth() / 2;
    int height = m_SceneFramebuffer->GetHeight() / 2;
    m_BloomFramebuffers[0]->Resize(width, height);
    m_BloomFramebuffers[1]->Resize(width, height);

    m_BloomFramebuffers[0]->Bind();
    m_SceneFramebuffer->BindColorTexture(0);
    m_BloomBrightShader->Use();
    m_BloomBrightShader->SetInt("u_SceneTexture", 0);
    m_BloomBrightShader->SetFloat("u_Threshold", m_Settings.BloomThreshold);
    DrawFullscreenTriangle();

    // Gaussian blur is separable: horizontal into buffer 1, then vertical back into buffer 0
    m_BloomBlurShader->Use();
    m_BloomBlurShader->SetInt("u_Texture", 0);
    for (int i = 0; i < m_Settings.BloomBlurPasses; ++i)
    {
        m_BloomFramebuffers[1]->Bind();
        m_BloomFramebuffers[0]->BindColorTexture(0);
        m_BloomBlurShader->SetBool("u_Horizontal", true);
        DrawFullscreenTriangle();

        m_BloomFramebuffers[0]->Bind();
        m_BloomFramebuffers[1]->BindColorTexture(0);
        m_BloomBlurShader->SetBool("u_Horizontal", false);
        DrawFullscreenTriangle();
    }
}

void Renderer::RenderPostProcess()
{
    m_SceneFramebuffer->BindColorTexture(0);
    m_BloomFramebuffers[0]->BindColorTexture(1);
    m_MaskFramebuffer->BindColorTexture(2);

    m_PostShader->Use();
    m_PostShader->SetInt("u_SceneTexture", 0);
    m_PostShader->SetInt("u_BloomTexture", 1);
    m_PostShader->SetFloat("u_BloomStrength", m_Settings.BloomStrength);
    m_PostShader->SetFloat("u_Exposure", m_Settings.Exposure);
    m_PostShader->SetInt("u_MaskTexture", 2);
    DrawFullscreenTriangle();
}

void Renderer::DrawFullscreenTriangle()
{
    m_EmptyVertexArray.Bind();
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void Renderer::AddPointLight(const PointLight& light)
{
    if (static_cast<int>(m_DynamicLights.size()) < MaxDynamicLights)
    {
        m_DynamicLights.push_back(light);
    }
}

void Renderer::CollectInstances(const GameObject& sceneRoot, ECS::EntityManager& entityManager)
{
    for (auto& [key, instances] : m_InstancesByBatch)
    {
        instances.Matrices.clear();
        instances.Flashes.clear();
    }

    m_Lamps.clear();
    CollectSceneObjects(sceneRoot, glm::mat4(1.0f));

    // Neighbours in an archetype almost always share mesh and material, so the map is rarely searched
    std::pair<Mesh*, Material*> lastKey = { nullptr, nullptr };
    BatchInstances* lastInstances = nullptr;
    entityManager.ForEach<Transform, MeshRenderer>([&](Transform& transform, MeshRenderer& renderer)
    {
        std::pair<Mesh*, Material*> key = { renderer.MeshPtr, renderer.MaterialPtr };
        if (lastInstances == nullptr || key != lastKey)
        {
            lastKey = key;
            lastInstances = &m_InstancesByBatch[key];
        }
        lastInstances->Matrices.push_back(transform.GetModelMatrix());
        lastInstances->Flashes.push_back(renderer.Flash);
    });

    // All batches in one buffer, each one knows where it starts
    m_InstanceMatrices.clear();
    m_InstanceFlashes.clear();
    m_Batches.clear();
    for (const auto& [key, instances] : m_InstancesByBatch)
    {
        if (instances.Matrices.empty())
        {
            continue;
        }

        InstanceBatch batch;
        batch.MeshPtr = key.first;
        batch.MaterialPtr = key.second;
        batch.StartIndexInSSBO = static_cast<unsigned int>(m_InstanceMatrices.size());
        batch.Count = static_cast<unsigned int>(instances.Matrices.size());
        m_Batches.push_back(batch);

        m_InstanceMatrices.insert(m_InstanceMatrices.end(), instances.Matrices.begin(), instances.Matrices.end());
        m_InstanceFlashes.insert(m_InstanceFlashes.end(), instances.Flashes.begin(), instances.Flashes.end());
    }

    m_InstanceSSBO->SetData(m_InstanceMatrices.data(), m_InstanceMatrices.size() * sizeof(glm::mat4));
    m_InstanceSSBO->Bind(0);

    // Same index as the matrix, a separate buffer keeps the shadow shader untouched
    m_InstanceFlashSSBO->SetData(m_InstanceFlashes.data(), m_InstanceFlashes.size() * sizeof(float));
    m_InstanceFlashSSBO->Bind(1);
}

void Renderer::RenderShadowMap(const glm::mat4& lightSpaceMatrix)
{
    m_ShadowMap->BeginRender();
    m_ShadowDepthInstancedShader->Use();
    m_ShadowDepthInstancedShader->SetMat4("u_LightSpaceMatrix", lightSpaceMatrix);
    for (const InstanceBatch& batch : m_Batches)
    {
        m_ShadowDepthInstancedShader->SetInt("u_InstanceOffset", static_cast<int>(batch.StartIndexInSSBO));
        batch.MeshPtr->DrawInstanced(batch.Count);
    }

    m_ShadowMap->EndRender();
}

void Renderer::CollectSceneObjects(const GameObject& object, const glm::mat4& parentMatrix)
{
    const glm::mat4 world = parentMatrix * object.GetTransform().GetModelMatrix();

    if (object.GetMesh() && object.GetMaterial())
    {
        BatchInstances& instances = m_InstancesByBatch[{ object.GetMesh().get(), object.GetMaterial().get() }];
        instances.Matrices.push_back(world);
        instances.Flashes.push_back(0.0f);
    }

    if (std::shared_ptr<PointLight> light = object.GetLight())
    {
        m_Lamps.push_back(*light);
        m_Lamps.back().Position = world[3];
    }

    for (const auto& child : object.GetChildren())
    {
        CollectSceneObjects(*child, world);
    }
}

glm::mat4 Renderer::ComputeLightSpaceMatrix(const glm::vec3& lightDirection, const Camera& camera) const
{
    constexpr float halfSize = 20.0f;
    constexpr float distance = 30.0f;

    // The box follows the point where the camera looks at the ground
    const glm::vec3 center = GetViewCenter(camera);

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

void Renderer::RenderMask(const GameObject& sceneRoot, const glm::mat4& viewProjection)
{
    m_MaskMultisampleFramebuffer->Bind();
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_MaskShader->Use();
    m_MaskShader->SetVec3("u_Color", glm::vec3(1.0f));
    DrawSelected(sceneRoot, glm::mat4(1.0f), viewProjection);
    m_MaskMultisampleFramebuffer->ResolveTo(*m_MaskFramebuffer);
}

void Renderer::DrawSelected(const GameObject& object, const glm::mat4& parentMatrix, const glm::mat4& viewProjection)
{
    if (&object == m_SelectedObject)
    {
        object.DrawDepth(*m_MaskShader, viewProjection, parentMatrix);
        return;
    }

    glm::mat4 world = parentMatrix * object.GetTransform().GetModelMatrix();
    for (const auto& child : object.GetChildren())
    {
        DrawSelected(*child, world, viewProjection);
    }
}

void Renderer::RenderGizmos(const std::vector<PointLight>& lamps, const glm::mat4& viewProjection)
{
    constexpr float gizmoSize = 0.08f;

    m_GizmoShader->Use();
    for (const PointLight& lamp : lamps)
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), lamp.Position);
        model = glm::scale(model, glm::vec3(gizmoSize));

        m_GizmoShader->SetMat4("u_MVP", viewProjection * model);
        m_GizmoShader->SetVec3("u_Color", lamp.Color);
        m_SphereMesh->Draw();
    }
}
