#pragma once

#include <map>
#include <memory>
#include <utility>
#include <vector>
#include <glm/glm.hpp>

#include "Core/Camera.h"
#include "Core/Window.h"
#include "ECS/EntityManager.h"
#include "Renderer/Buffers/ShaderStorageBuffer.h"
#include "Renderer/Buffers/VertexArray.h"
#include "Renderer/Core/Framebuffer.h"
#include "Renderer/Core/GpuProfiler.h"
#include "Renderer/Core/Material.h"
#include "Renderer/Core/Mesh.h"
#include "Renderer/Core/ShadowMap.h"
#include "Renderer/RenderSettings.h"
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
                ECS::EntityManager& entityManager, const DirectionalLight& sun);

    std::shared_ptr<Shader> GetDefaultShader() const { return m_DefaultShader; }
    std::shared_ptr<Shader> GetInstancedShader() const { return m_InstancedShader; }

    RenderSettings& GetSettings() { return m_Settings; }
    void SetSelectedObject(const GameObject* object) { m_SelectedObject = object; }

    // Lights for this frame only, up to MaxDynamicLights
    void AddPointLight(const PointLight& light);

    static constexpr int MaxDynamicLights = 64;

private:
    void CollectInstances(const GameObject& sceneRoot, ECS::EntityManager& entityManager);
    void CollectSceneObjects(const GameObject& object, const glm::mat4& parentMatrix);
    void RenderShadowMap(const glm::mat4& lightSpaceMatrix);
    void RenderScenePass(const Camera& camera, const Window& window, const GameObject& sceneRoot,
                         const DirectionalLight& sun,
                         const glm::vec3& lightDirection, const glm::mat4& lightSpaceMatrix);
    void RenderGizmos(const std::vector<PointLight>& lamps, const glm::mat4& viewProjection);
    void RenderBloom();
    void RenderPostProcess();
    void DrawFullscreenTriangle();
    glm::mat4 ComputeLightSpaceMatrix(const glm::vec3& lightDirection, const Camera& camera) const;
    
    void RenderMask(const GameObject& sceneRoot, const glm::mat4& viewProjection);
    void DrawSelected(const GameObject& object, const glm::mat4& parentMatrix, const glm::mat4& viewProjection);

private:
    std::shared_ptr<Shader> m_DefaultShader;

    std::shared_ptr<Shader> m_MaskShader;
    std::shared_ptr<Shader> m_GizmoShader;
    std::shared_ptr<Mesh> m_SphereMesh;

    std::unique_ptr<ShadowMap> m_ShadowMap;

    // The scene is drawn into the multisampled one in HDR, then resolved into the normal one for post
    std::unique_ptr<Framebuffer> m_MultisampleFramebuffer;
    std::unique_ptr<Framebuffer> m_SceneFramebuffer;
    
    std::unique_ptr<Framebuffer> m_MaskMultisampleFramebuffer;
    std::unique_ptr<Framebuffer> m_MaskFramebuffer;

    std::shared_ptr<Shader> m_PostShader;
    // OpenGL needs some VAO bound to draw, even when vertices come from gl_VertexID
    VertexArray m_EmptyVertexArray;

    // Two half-size buffers, the blur ping-pongs between them
    std::unique_ptr<Framebuffer> m_BloomFramebuffers[2];
    std::shared_ptr<Shader> m_BloomBrightShader;
    std::shared_ptr<Shader> m_BloomBlurShader;

    std::shared_ptr<Shader> m_InstancedShader;
    std::shared_ptr<Shader> m_ShadowDepthInstancedShader;
    std::unique_ptr<ShaderStorageBuffer> m_InstanceSSBO;
    std::unique_ptr<ShaderStorageBuffer> m_InstanceFlashSSBO;

    struct InstanceBatch
    {
        Mesh* MeshPtr = nullptr;
        Material* MaterialPtr = nullptr;
        // Start in the instance buffer
        unsigned int StartIndexInSSBO = 0;
        unsigned int Count = 0;
    };

    struct BatchInstances
    {
        std::vector<glm::mat4> Matrices;
        std::vector<float> Flashes;
    };

    // One draw call per mesh + material. Kept between frames to reuse memory
    std::map<std::pair<Mesh*, Material*>, BatchInstances> m_InstancesByBatch;
    std::vector<InstanceBatch> m_Batches;
    std::vector<glm::mat4> m_InstanceMatrices;
    std::vector<float> m_InstanceFlashes;

    std::vector<PointLight> m_DynamicLights;
    // Every lamp of the scene, only the nearest ones are sent to the shader
    std::vector<PointLight> m_Lamps;

    RenderSettings m_Settings;
    GpuProfiler m_GpuProfiler;
    
    const GameObject* m_SelectedObject = nullptr;
};
