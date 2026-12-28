#include "SurvivorsGame.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

#include <imgui.h>

#include "Core/Profiler.h"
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

    GetEngine().GetAudio().PlayMusic("Content/Sounds/music.ogg");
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
        GetEngine().GetAudio().Play("Content/Sounds/gameover.ogg");
    }

    // Esc pauses only normal play, game over and level up already have their own menu
    if (InputSystem::IsKeyJustPressed(GLFW_KEY_ESCAPE) && !m_IsGameOver && !m_IsChoosingUpgrade)
    {
        m_IsPausedByPlayer = !m_IsPausedByPlayer;
    }

    // With the editor camera on, input goes to it
    bool canControl = !IsEditorActive();
    bool isPaused = m_IsGameOver || m_IsChoosingUpgrade || m_IsPausedByPlayer;
    m_Player->SetInputEnabled(canControl && !isPaused);
    
    if (!isPaused)
    {
        if (!m_EnemyTypes.empty())
        {
            int aliveEnemies = static_cast<int>(m_CrowdMovement.GetEntities().size());
            m_EnemySpawner.Update(GetEntityManager(), m_EnemyTypes, m_Player->transform.Position, aliveEnemies, deltaTime);
        }

        m_CrowdMovement.Update(GetEntityManager(), m_Player->transform.Position, deltaTime);
        float healthBefore = m_Player->GetHealth();
        ApplyEnemyDamage(deltaTime);
        float damageTaken = healthBefore - m_Player->GetHealth();
        if (damageTaken > 0.0f)
        {
            // Contact damage comes in tiny pieces every frame, so shake by damage per second
            float damagePerSecond = damageTaken / deltaTime;
            m_CameraController.KeepShakeAtLeast(damagePerSecond * m_ShakePerDamagePerSecond);
        }

        if (canControl)
        {
            UpdatePlayerAim();
            UpdateShooting(deltaTime);
        }

        FadeHitFlash(deltaTime);
        m_Projectiles.Update(GetEntityManager(), m_CrowdMovement, deltaTime);
        if (m_Projectiles.HasHits())
        {
            GetEngine().GetAudio().Play("Content/Sounds/hit.ogg", 0.35f, 0.15f);
        }

        m_Pickups.SpawnDrops(GetEntityManager(), m_Projectiles.GetDeathPositions());

        PickupResult picked = m_Pickups.Update(GetEntityManager(), m_Player->transform.Position, deltaTime);
        if (picked.Any)
        {
            GetEngine().GetAudio().Play("Content/Sounds/pickup.ogg");
        }
        m_Player->Heal(picked.Healing);
        AddExperience(picked.Experience);
    }

    m_CameraController.Update(m_Player->transform.Position, deltaTime, canControl);

    DrawHUD();
}

void SurvivorsGame::ApplyEnemyDamage(float deltaTime)
{
    PROFILE_SCOPE("Enemy Damage");

    if (m_IsInvincible)
    {
        return;
    }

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

void SurvivorsGame::FadeHitFlash(float deltaTime)
{
    PROFILE_SCOPE("Hit Flash");

    GetEntityManager().ForEach<MeshRenderer>([&](MeshRenderer& renderer)
    {
        renderer.Flash = glm::max(renderer.Flash - m_HitFlashFadeSpeed * deltaTime, 0.0f);
    });
}

void SurvivorsGame::DrawHUD()
{
    PROFILE_SCOPE("HUD");

    float survivedTime = m_EnemySpawner.GetElapsedTime();
    int kills = m_Projectiles.GetKillCount();

    m_HUD.DrawStats(m_Player->GetHealth(), m_Player->GetMaxHealth(), survivedTime, kills,
                    m_Level, m_Experience, GetExperienceToNextLevel());
    
    // Bars must match what is on screen, also with the editor camera
    const Camera& camera = GetActiveCamera();
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    glm::mat4 viewProjection = camera.GetProjectionMatrix(viewport->Size.x / viewport->Size.y) * camera.GetViewMatrix();

    GetEntityManager().ForEach<Transform, Enemy>([&](Transform& transform, Enemy& enemy)
    {
        if (enemy.Health < enemy.MaxHealth)
        {
            glm::vec3 overHead = transform.Position + glm::vec3(0.0f, 0.95f * transform.Scale.y, 0.0f);
            m_HUD.DrawWorldHealthBar(viewProjection, overHead, enemy.Health / enemy.MaxHealth);
        }
    });

    if (m_IsChoosingUpgrade)
    {
        int picked = m_HUD.DrawUpgradeChoice(m_Level, m_UpgradeOptions);
        if (picked >= 0)
        {
            GetEngine().GetAudio().Play("Content/Sounds/click.ogg");
            ApplyUpgrade(m_UpgradeOptions[picked]);
            m_IsChoosingUpgrade = false;

            // Enough experience can be left for one more level
            AddExperience(0.0f);
        }
    }

    if (m_IsGameOver && m_HUD.DrawGameOver(survivedTime, kills))
    {
        GetEngine().GetAudio().Play("Content/Sounds/click.ogg");
        Restart();
    }

    if (m_IsPausedByPlayer)
    {
        Audio& audio = GetEngine().GetAudio();
        float musicVolume = audio.GetMusicVolume();
        float soundVolume = audio.GetSoundVolume();
        PauseMenuAction action = m_HUD.DrawPauseMenu(musicVolume, soundVolume);
        audio.SetMusicVolume(musicVolume);
        audio.SetSoundVolume(soundVolume);
        if (action != PauseMenuAction::None)
        {
            GetEngine().GetAudio().Play("Content/Sounds/click.ogg");
        }

        switch (action)
        {
        case PauseMenuAction::Resume:
            m_IsPausedByPlayer = false;
            break;
        case PauseMenuAction::Restart:
            Restart();
            break;
        case PauseMenuAction::Quit:
            Quit();
            break;
        default:
            break;
        }
    }

    if (m_HUD.ConsumeHover())
    {
        GetEngine().GetAudio().Play("Content/Sounds/hover.ogg", 0.35f);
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
    GetEngine().GetAudio().Play("Content/Sounds/levelup.ogg");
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

    ImGui::SeparatorText("Stress test");
    ImGui::Text("Enemies: %d", static_cast<int>(m_CrowdMovement.GetEntities().size()));
    ImGui::Checkbox("Invincible", &m_IsInvincible);
    ImGui::SliderInt("Max enemies", &m_EnemySpawner.MaxEnemies, 100, 20000);

    for (int count : { 500, 2000, 5000 })
    {
        ImGui::PushID(count);
        if (ImGui::Button(("+" + std::to_string(count)).c_str()))
        {
            m_EnemySpawner.SpawnMany(GetEntityManager(), m_EnemyTypes, m_Player->transform.Position, count);
        }
        ImGui::PopID();
        ImGui::SameLine();
    }
    ImGui::NewLine();

    ImGui::End();
}

void SurvivorsGame::OnStop()
{
    if (m_Player)
    {
        Restart();
    }
}

void SurvivorsGame::Restart()
{
    ECS::EntityManager& entityManager = GetEntityManager();

    // Collect first, destroying inside ForEach would break the loop
    std::vector<ECS::Entity> toDestroy;
    entityManager.ForEach<Enemy>([&](Enemy& enemy) { toDestroy.push_back(enemy.Self); });
    entityManager.ForEach<Projectile>([&](Projectile& projectile) { toDestroy.push_back(projectile.Self); });
    entityManager.ForEach<Pickup>([&](Pickup& pickup) { toDestroy.push_back(pickup.Self); });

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
    m_IsPausedByPlayer = false;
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
    PROFILE_SCOPE("Shooting");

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

    GetEngine().GetAudio().Play("Content/Sounds/shot.wav", 1.0f, 0.1f);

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

    auto setGround = [&floorMaterial](const std::string& sampler, const std::string& file, unsigned int slot, bool isColor)
    {
        const std::string path = FileSystem::GetTexturePath("PolyHaven/" + file + "_2k.jpg");
        floorMaterial->SetTexture(sampler, std::make_shared<Texture>(path, false, isColor), slot);
    };
    // Slot 3 is taken by the shadow map
    setGround("u_Texture1", "leaf_scattered_gravel_diff", 0, true);
    setGround("u_NormalMap", "leaf_scattered_gravel_nor_gl", 2, false);
    setGround("u_PatchDiffuse", "brown_mud_leaves_01_diff", 4, true);
    setGround("u_PatchNormal", "brown_mud_leaves_01_nor_gl", 5, false);
    setGround("u_PathDiffuse", "forest_ground_04_diff", 6, true);
    setGround("u_PathNormal", "forest_ground_04_nor_gl", 7, false);
    floorMaterial->SetFloat("u_IsTerrain", 1.0f);
    floorMaterial->SetFloat("u_HasDiffuseMap", 1.0f);
    floorMaterial->SetFloat("u_HasSpecularMap", 0.0f);
    floorMaterial->SetFloat("u_HasNormalMap", 0.0f);
    floorMaterial->SetFloat("u_MixValue", 0.0f);

    // One texture is 4x4 m, so 35 repeats cover the 140 m floor
    auto floor = std::make_shared<GameObject>("Floor");
    floor->SetMesh(Primitives::CreatePlane(140.0f, glm::vec3(1.0f), 35.0f));
    floor->SetMaterial(floorMaterial);
    floor->transform.Position.y = FloorHeight;
    GetSceneRoot().AddChild(floor);
}

void SurvivorsGame::LoadEnemyType(UnitTypeId id, const char* modelFile, float speed, float healthMultiplier, float spawnWeight, float scale)
{
    std::shared_ptr<GameObject> model = ModelLoader::LoadModel(
        FileSystem::GetModelPath(std::string("MiniCharacters/") + modelFile), GetRenderer().GetInstancedShader(), false);

    if (!model || model->GetChildren().empty())
    {
        std::cout << "[ERROR] Enemy model was not loaded: " << modelFile << std::endl;
        return;
    }

    const std::shared_ptr<GameObject>& mesh = model->GetChildren()[0];

    UnitType& type = GetUnitType(id);
    type.MeshAsset = mesh->GetMesh();
    type.MaterialAsset = mesh->GetMaterial();
    type.Speed = speed;
    type.HealthMultiplier = healthMultiplier;
    type.SpawnWeight = spawnWeight;
    type.Scale = scale;

    m_EnemyTypes.push_back(&type);
}

void SurvivorsGame::CreateUnitTypes()
{
    m_UnitTypes.resize(static_cast<size_t>(UnitTypeId::Count));
    
    LoadEnemyType(UnitTypeId::Zombie, "character-zombie.obj", 2.0f, 1.0f, 0.7f, 1.0f);
    LoadEnemyType(UnitTypeId::Alien, "character-alien.obj", 3.5f, 0.6f, 0.2f, 1.0f);
    LoadEnemyType(UnitTypeId::Robot, "character-robot.obj", 1.2f, 4.0f, 0.1f, 1.2f);

    UnitType& bullet = GetUnitType(UnitTypeId::Bullet);
    bullet.MeshAsset = Primitives::CreateSphere(glm::vec3(0.02f));
    bullet.MaterialAsset = std::make_shared<Material>(GetRenderer().GetInstancedShader());
    bullet.MaterialAsset->SetFloat("u_HasDiffuseMap", 0.0f);
    bullet.MaterialAsset->SetFloat("u_HasSpecularMap", 0.0f);
    bullet.MaterialAsset->SetFloat("u_HasNormalMap", 0.0f);
    bullet.MaterialAsset->SetFloat("u_MixValue", 0.0f);
    
    // Glow, so bullets stay bright in shadow too
    bullet.MaterialAsset->SetVector3("u_Emissive", glm::vec3(2.0f, 0.1f, 0.05f));
    bullet.Speed = 20.0f;

    // Linear HDR colors: other channels near zero keep them saturated after gamma
    CreatePickupType(UnitTypeId::ExperienceGem, glm::vec3(0.0f, 2.0f, 0.08f), 0.075f);
    CreatePickupType(UnitTypeId::BigExperienceGem, glm::vec3(0.0f, 0.1f, 2.0f), 0.15f);
    CreatePickupType(UnitTypeId::HealthPickup, glm::vec3(2.0f, 0.02f, 0.15f), 0.13f);
    CreatePickupType(UnitTypeId::MagnetPickup, glm::vec3(2.0f, 0.7f, 0.0f), 0.15f);

    m_Pickups.SetTypes(&GetUnitType(UnitTypeId::ExperienceGem), &GetUnitType(UnitTypeId::BigExperienceGem),
                       &GetUnitType(UnitTypeId::HealthPickup), &GetUnitType(UnitTypeId::MagnetPickup));
}

void SurvivorsGame::CreatePickupType(UnitTypeId id, const glm::vec3& glow, float scale)
{
    UnitType& type = GetUnitType(id);
    // Dark base, so the sun doesn't wash the glow out to white
    type.MeshAsset = Primitives::CreateSphere(glm::vec3(0.02f));
    type.MaterialAsset = std::make_shared<Material>(GetRenderer().GetInstancedShader());
    type.MaterialAsset->SetFloat("u_HasDiffuseMap", 0.0f);
    type.MaterialAsset->SetFloat("u_HasSpecularMap", 0.0f);
    type.MaterialAsset->SetFloat("u_HasNormalMap", 0.0f);
    type.MaterialAsset->SetFloat("u_MixValue", 0.0f);
    type.MaterialAsset->SetVector3("u_Emissive", glow);
    type.Scale = scale;
}
