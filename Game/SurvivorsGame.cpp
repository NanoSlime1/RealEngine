#include "SurvivorsGame.h"

#include <cmath>
#include <iostream>

#include <imgui.h>

#include "GameComponents.h"
#include "Player.h"
#include "Core/Engine.h"
#include "Core/InputSystem.h"
#include "Core/Utils/FileSystem.h"
#include "Renderer/Core/ModelLoader.h"
#include "Renderer/Renderer.h"
#include "Renderer/Core/Primitives.h"
#include "Scene/Components.h"

void SurvivorsGame::OnStart()
{
    Game::OnStart();

    m_Player = std::make_shared<Player>();
    m_Player->transform.Position.y = FloorHeight;

    std::shared_ptr<GameObject> model = ModelLoader::LoadModel(
        FileSystem::GetModelPath("MiniCharacters/character-male-b.obj"), GetRenderer().GetDefaultShader(), false);

    if (!model)
    {
        std::cout << "[ERROR] ModelLoader returned nullptr!" << std::endl;
    }
    else
    {
        m_Player->AddChild(model);
        GetSceneRoot().AddChild(m_Player);
    }

    CreateFloor();
    CreateUnitTypes();

    m_CameraController.SnapTo(m_Player->transform.Position);
    SetGameCamera(&m_CameraController.GetCamera());

    // Shows up in the Window menu and hides with F1
    GetEngine().GetEditor().AddPanel("Camera", [this]() { m_CameraController.DrawDebugUI(); });
    m_Player->SetCamera(&m_CameraController.GetCamera());
}

void SurvivorsGame::OnUpdate(float deltaTime)
{
    Game::OnUpdate(deltaTime);

    if (m_Player)
    {
        const UnitType& zombie = GetUnitType(UnitTypeId::Zombie);
        if (zombie.MeshAsset && zombie.MaterialAsset)
        {
            // Count from last frame, good enough for the limit
            int aliveEnemies = static_cast<int>(m_CrowdMovement.GetEntities().size());
            m_EnemySpawner.Update(GetEntityManager(), zombie, m_Player->transform.Position, aliveEnemies, deltaTime);
        }

        m_CrowdMovement.Update(GetEntityManager(), m_Player->transform.Position, deltaTime);

        // With the editor camera on, input goes to it
        bool canControl = !IsEditorCameraActive();
        m_Player->SetInputEnabled(canControl);
        m_CameraController.Update(m_Player->transform.Position, deltaTime, canControl);

        if (canControl)
        {
            UpdatePlayerAim();
            UpdateShooting(deltaTime);
        }
    }

    m_Projectiles.Update(GetEntityManager(), m_CrowdMovement, deltaTime);

    // Bullets light up the floor
    GetEntityManager().ForEach<Transform, Projectile>([&](Transform& transform, Projectile& projectile)
    {
        PointLight light;
        light.Position = transform.Position;
        light.Color = glm::vec3(1.0f, 0.1f, 0.05f);
        light.Intensity = 2.0f;
        light.Radius = 3.0f;
        GetRenderer().AddPointLight(light);
    });
}

void SurvivorsGame::UpdateShooting(float deltaTime)
{
    m_FireCooldown -= deltaTime;

    // Don't shoot when clicking on UI
    bool wantsToFire = InputSystem::IsMouseButtonPressed(GLFW_MOUSE_BUTTON_LEFT) && !ImGui::GetIO().WantCaptureMouse;
    if (!wantsToFire || m_FireCooldown > 0.0f)
    {
        return;
    }
    m_FireCooldown = m_FireInterval;

    // Shoot from the chest to the aim point
    glm::vec3 chest = m_Player->transform.Position + glm::vec3(0.0f, 0.4f, 0.0f);
    glm::vec3 direction = m_AimPoint - chest;
    direction.y = 0.0f;
    if (glm::length(direction) < 0.001f)
    {
        return;
    }
    direction = glm::normalize(direction);

    // Start a bit in front of the player
    glm::vec3 spawnPosition = chest + direction * 0.5f;

    m_Projectiles.Spawn(GetEntityManager(), GetUnitType(UnitTypeId::Bullet), spawnPosition, direction);
}

void SurvivorsGame::UpdatePlayerAim()
{
    // Mouse is over UI
    if (ImGui::GetIO().WantCaptureMouse)
    {
        return;
    }

    const Window& window = GetEngine().GetWindow();

    glm::vec3 rayOrigin;
    glm::vec3 rayDirection;
    m_CameraController.GetCamera().ScreenPointToRay(
        InputSystem::GetMouseX(), InputSystem::GetMouseY(),
        static_cast<float>(window.GetWidth()), static_cast<float>(window.GetHeight()),
        rayOrigin, rayDirection);

    // The ray never hits the plane
    if (rayDirection.y >= -0.0001f)
    {
        return;
    }

    // Bullets fly at chest height, so aim at that height
    float aimHeight = m_Player->transform.Position.y + 0.4f;
    float t = (aimHeight - rayOrigin.y) / rayDirection.y;

    m_AimPoint = rayOrigin + rayDirection * t;
    m_Player->SetAimTarget(m_AimPoint);
}

void SurvivorsGame::CreateFloor()
{    
    auto floorMaterial = std::make_shared<Material>(GetRenderer().GetDefaultShader());
    floorMaterial->SetFloat("u_HasDiffuseMap", 0.0f);
    floorMaterial->SetFloat("u_HasSpecularMap", 0.0f);
    floorMaterial->SetFloat("u_HasNormalMap", 0.0f);
    floorMaterial->SetFloat("u_MixValue", 0.0f);

    auto floor = std::make_shared<GameObject>("Floor");
    floor->SetMesh(Primitives::CreatePlane(100.0f, glm::vec3(92.0f, 64.0f, 51.0f) / 255.0f));
    floor->SetMaterial(floorMaterial);
    floor->transform.Position.y = FloorHeight;
    GetSceneRoot().AddChild(floor);
}

void SurvivorsGame::CreateUnitTypes()
{
    m_UnitTypes.resize(static_cast<size_t>(UnitTypeId::Count));
    
    std::shared_ptr<GameObject> zombieModel = ModelLoader::LoadModel(
        FileSystem::GetModelPath("MiniCharacters/character-zombie.obj"), GetRenderer().GetInstancedShader(), false);
    
    if (zombieModel && !zombieModel->GetChildren().empty())
    {
        const std::shared_ptr<GameObject>& mesh = zombieModel->GetChildren()[0];

        UnitType& zombie = GetUnitType(UnitTypeId::Zombie);
        zombie.MeshAsset = mesh->GetMesh();
        zombie.MaterialAsset = mesh->GetMaterial();
        zombie.Speed = 1.0f;
    }

    UnitType& bullet = GetUnitType(UnitTypeId::Bullet);
    bullet.MeshAsset = Primitives::CreateSphere();
    bullet.MaterialAsset = std::make_shared<Material>(GetRenderer().GetInstancedShader());
    bullet.MaterialAsset->SetFloat("u_HasDiffuseMap", 0.0f);
    bullet.MaterialAsset->SetFloat("u_HasSpecularMap", 0.0f);
    bullet.MaterialAsset->SetFloat("u_HasNormalMap", 0.0f);
    bullet.MaterialAsset->SetFloat("u_MixValue", 0.0f);
    
    // Glow, so bullets stay bright in shadow too
    bullet.MaterialAsset->SetVector3("u_Emissive", glm::vec3(1.5f, 0.1f, 0.05f));
    bullet.Speed = 20.0f;
}
