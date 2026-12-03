#include "SurvivorsGame.h"

#include <algorithm>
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

namespace
{
    // Start values of a run, upgrades change them
    constexpr float BaseFireInterval = 0.12f;
    constexpr float BaseBulletDamage = 10.0f;
}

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
    ResetProgress();

    m_CameraController.SnapTo(m_Player->transform.Position);
    SetGameCamera(&m_CameraController.GetCamera());

    // Shows up in the Window menu and hides with F1
    GetEngine().GetEditor().AddPanel("Camera", [this]() { m_CameraController.DrawDebugUI(); });
    GetEngine().GetEditor().AddPanel("Player", [this]() { DrawPlayerDebugUI(); });
    m_Player->SetCamera(&m_CameraController.GetCamera());
}

void SurvivorsGame::OnUpdate(float deltaTime)
{
    Game::OnUpdate(deltaTime);

    if (!m_Player)
    {
        return;
    }

    if (!m_IsGameOver && m_Player->IsDead())
    {
        m_IsGameOver = true;
    }

    // With the editor camera on, input goes to it
    bool canControl = !IsEditorCameraActive();
    bool isPaused = m_IsGameOver || m_IsChoosingUpgrade;
    m_Player->SetInputEnabled(canControl && !isPaused);

    // While paused everything stops, only the camera and UI keep going
    if (!isPaused)
    {
        const UnitType& zombie = GetUnitType(UnitTypeId::Zombie);
        if (zombie.MeshAsset && zombie.MaterialAsset)
        {
            // Count from last frame, good enough for the limit
            int aliveEnemies = static_cast<int>(m_CrowdMovement.GetEntities().size());
            m_EnemySpawner.Update(GetEntityManager(), zombie, m_Player->transform.Position, aliveEnemies, deltaTime);
        }

        m_CrowdMovement.Update(GetEntityManager(), m_Player->transform.Position, deltaTime);
        ApplyEnemyDamage(deltaTime);

        if (canControl)
        {
            UpdatePlayerAim();
            UpdateShooting(deltaTime);
        }

        m_Projectiles.Update(GetEntityManager(), m_CrowdMovement, deltaTime);

        m_ExperienceSystem.SpawnGems(GetEntityManager(), GetUnitType(UnitTypeId::ExperienceGem), m_Projectiles.GetDeathPositions());
        AddExperience(m_ExperienceSystem.Update(GetEntityManager(), m_Player->transform.Position, deltaTime));
    }

    m_CameraController.Update(m_Player->transform.Position, deltaTime, canControl);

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

    DrawHUD();
}

void SurvivorsGame::ApplyEnemyDamage(float deltaTime)
{
    const glm::vec3& playerPosition = m_Player->transform.Position;
    const std::vector<glm::vec3>& enemyPositions = m_CrowdMovement.GetPositions();

    m_CrowdMovement.GetGrid().QueryNeighbors(playerPosition, m_Neighbors);

    for (int i : m_Neighbors)
    {
        glm::vec3 offset = enemyPositions[i] - playerPosition;
        offset.y = 0.0f;

        if (glm::length(offset) < m_EnemyAttackRange)
        {
            m_Player->TakeDamage(m_EnemyDamagePerSecond * deltaTime);
        }
    }
}

void SurvivorsGame::DrawHUD()
{
    float survivedTime = m_EnemySpawner.GetElapsedTime();
    int kills = m_Projectiles.GetKillCount();

    m_HUD.DrawStats(m_Player->GetHealth(), m_Player->GetMaxHealth(), survivedTime, kills,
                    m_Level, m_Experience, GetExperienceToNextLevel());

    // Bars only over hurt zombies, so a full crowd doesn't turn into a wall of bars
    const Camera& camera = m_CameraController.GetCamera();
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    glm::mat4 viewProjection = camera.GetProjectionMatrix(viewport->Size.x / viewport->Size.y) * camera.GetViewMatrix();

    GetEntityManager().ForEach<Transform, Enemy>([&](Transform& transform, Enemy& enemy)
    {
        if (enemy.Health < enemy.MaxHealth)
        {
            glm::vec3 overHead = transform.Position + glm::vec3(0.0f, 0.95f, 0.0f);
            m_HUD.DrawWorldHealthBar(viewProjection, overHead, enemy.Health / enemy.MaxHealth);
        }
    });

    if (m_IsChoosingUpgrade)
    {
        int picked = m_HUD.DrawUpgradeChoice(m_Level, m_UpgradeOptions);
        if (picked >= 0)
        {
            ApplyUpgrade(m_UpgradeOptions[picked]);
            m_IsChoosingUpgrade = false;

            // Enough experience can be left for one more level
            AddExperience(0.0f);
        }
    }

    if (m_IsGameOver && m_HUD.DrawGameOver(survivedTime, kills))
    {
        Restart();
    }
}

void SurvivorsGame::AddExperience(float amount)
{
    m_Experience += amount;

    if (m_IsChoosingUpgrade || m_Experience < GetExperienceToNextLevel())
    {
        return;
    }

    m_Experience -= GetExperienceToNextLevel();
    ++m_Level;
    m_IsChoosingUpgrade = true;
    RollUpgradeOptions();
}

float SurvivorsGame::GetExperienceToNextLevel() const
{
    return 5.0f + 5.0f * static_cast<float>(m_Level - 1);
}

void SurvivorsGame::RollUpgradeOptions()
{
    std::vector<UpgradeType> all;
    for (int i = 0; i < static_cast<int>(UpgradeType::Count); ++i)
    {
        all.push_back(static_cast<UpgradeType>(i));
    }

    std::shuffle(all.begin(), all.end(), m_Random);
    m_UpgradeOptions.assign(all.begin(), all.begin() + 3);
}

void SurvivorsGame::ApplyUpgrade(UpgradeType upgrade)
{
    switch (upgrade)
    {
    case UpgradeType::FireRate:
        m_FireInterval *= 0.85f;
        break;
    case UpgradeType::Damage:
        m_Projectiles.Damage *= 1.25f;
        break;
    case UpgradeType::Multishot:
        ++m_BulletCount;
        break;
    case UpgradeType::MoveSpeed:
        m_Player->SetMovementSpeed(m_Player->GetMovementSpeed() * 1.1f);
        break;
    case UpgradeType::MaxHealth:
        m_Player->AddMaxHealth(20.0f);
        break;
    default:
        break;
    }
}

void SurvivorsGame::DrawPlayerDebugUI()
{
    ImGui::Begin("Player");

    ImGui::Text("Health: %.0f / %.0f", m_Player->GetHealth(), m_Player->GetMaxHealth());
    ImGui::Text("Level %d, experience %.0f / %.0f", m_Level, m_Experience, GetExperienceToNextLevel());

    // Until enemies deal damage, this is how to test game over
    if (ImGui::Button("-20 HP"))
    {
        m_Player->TakeDamage(20.0f);
    }
    ImGui::SameLine();
    if (ImGui::Button("Kill"))
    {
        m_Player->TakeDamage(m_Player->GetMaxHealth());
    }
    ImGui::SameLine();
    if (ImGui::Button("+5 XP"))
    {
        AddExperience(5.0f);
    }

    ImGui::End();
}

void SurvivorsGame::Restart()
{
    ECS::EntityManager& entityManager = GetEntityManager();

    // Collect first, destroying inside ForEach would break the loop
    std::vector<ECS::Entity> toDestroy;
    entityManager.ForEach<Enemy>([&](Enemy& enemy) { toDestroy.push_back(enemy.Self); });
    entityManager.ForEach<Projectile>([&](Projectile& projectile) { toDestroy.push_back(projectile.Self); });
    entityManager.ForEach<ExperienceGem>([&](ExperienceGem& gem) { toDestroy.push_back(gem.Self); });

    for (ECS::Entity entity : toDestroy)
    {
        entityManager.DestroyEntity(entity);
    }

    m_Player->ResetStats();
    m_Player->transform.Position = glm::vec3(0.0f, FloorHeight, 0.0f);
    m_Player->transform.Rotation = glm::vec3(0.0f);

    m_EnemySpawner.Reset();
    m_Projectiles.ResetKillCount();
    m_CameraController.SnapTo(m_Player->transform.Position);
    ResetProgress();

    m_IsGameOver = false;
}

void SurvivorsGame::ResetProgress()
{
    m_FireInterval = BaseFireInterval;
    m_FireCooldown = 0.0f;
    m_BulletCount = 1;
    m_Projectiles.Damage = BaseBulletDamage;

    m_Level = 1;
    m_Experience = 0.0f;
    m_IsChoosingUpgrade = false;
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

    // Several bullets fan out around the aim direction
    for (int i = 0; i < m_BulletCount; ++i)
    {
        float angle = glm::radians((i - (m_BulletCount - 1) * 0.5f) * m_BulletSpread);
        glm::vec3 bulletDirection(
            direction.x * std::cos(angle) + direction.z * std::sin(angle),
            0.0f,
            -direction.x * std::sin(angle) + direction.z * std::cos(angle));

        // Start a bit in front of the player
        glm::vec3 spawnPosition = chest + bulletDirection * 0.5f;
        m_Projectiles.Spawn(GetEntityManager(), GetUnitType(UnitTypeId::Bullet), spawnPosition, bulletDirection);
    }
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

    UnitType& gem = GetUnitType(UnitTypeId::ExperienceGem);
    gem.MeshAsset = Primitives::CreateSphere();
    gem.MaterialAsset = std::make_shared<Material>(GetRenderer().GetInstancedShader());
    gem.MaterialAsset->SetFloat("u_HasDiffuseMap", 0.0f);
    gem.MaterialAsset->SetFloat("u_HasSpecularMap", 0.0f);
    gem.MaterialAsset->SetFloat("u_HasNormalMap", 0.0f);
    gem.MaterialAsset->SetFloat("u_MixValue", 0.0f);
    gem.MaterialAsset->SetVector3("u_Emissive", glm::vec3(0.1f, 1.0f, 0.4f));
}
