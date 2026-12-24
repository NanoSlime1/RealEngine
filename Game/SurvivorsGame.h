#pragma once

#include <memory>
#include <random>
#include <vector>

#include "Core/Game.h"
#include "GameHUD.h"
#include "TopDownCameraController.h"
#include "UnitType.h"
#include "Upgrades.h"
#include "Systems/CrowdMovementSystem.h"
#include "Systems/EnemySpawnSystem.h"
#include "Systems/PickupSystem.h"
#include "Systems/ProjectileSystem.h"

class Player;
class GameObject;

class SurvivorsGame : public Game
{
public:
    void OnStart() override;
    void OnUpdate(float deltaTime) override;
    void OnStop() override;

private:
    void CreateFloor();
    void CreateUnitTypes();
    void CreatePickupType(UnitTypeId id, const glm::vec3& glow, float scale);
    void LoadEnemyType(UnitTypeId id, const char* modelFile, float speed, float healthMultiplier, float spawnWeight, float scale);
    void UpdatePlayerAim();
    void UpdateShooting(float deltaTime);
    void ApplyEnemyDamage(float deltaTime);
    void FadeHitFlash(float deltaTime);
    void DrawHUD();
    void DrawPlayerDebugUI();
    void Restart();
    void ResetProgress();

    void AddExperience(float amount);
    float GetExperienceToNextLevel() const;
    void RollUpgradeOptions();
    void ApplyUpgrade(UpgradeType upgrade);

    UnitType& GetUnitType(UnitTypeId id) { return m_UnitTypes[static_cast<size_t>(id)]; }
    
    float FloorHeight = -1.75f;

    std::shared_ptr<Player> m_Player;
    std::vector<UnitType> m_UnitTypes;
    std::vector<const UnitType*> m_EnemyTypes;

    CrowdMovementSystem m_CrowdMovement;
    ProjectileSystem m_Projectiles;
    EnemySpawnSystem m_EnemySpawner;
    PickupSystem m_Pickups;

    // Seconds between shots
    float m_FireInterval = 0.12f;
    float m_FireCooldown = 0.0f;
    int m_BulletCount = 1;
    // Angle between bullets in one shot
    float m_BulletSpread = 10.0f;
    // Where the player aims in the world
    glm::vec3 m_AimPoint = glm::vec3(0.0f);

    TopDownCameraController m_CameraController;

    // Damage from every zombie touching the player
    float m_EnemyDamagePerSecond = 10.0f;
    float m_EnemyAttackRange = 0.9f;

    // Flash goes from 1 to 0 in about 0.12 s
    float m_HitFlashFadeSpeed = 8.0f;
    // 10 damage per second (one enemy) gives a light shake, 25+ the full one
    float m_ShakePerDamagePerSecond = 0.04f;
    std::vector<int> m_Neighbors;

    GameHUD m_HUD;
    bool m_IsGameOver = false;
    bool m_IsPausedByPlayer = false;
    // Stress test: enemies can't hurt the player
    bool m_IsInvincible = false;

    int m_Level = 1;
    float m_Experience = 0.0f;
    bool m_IsChoosingUpgrade = false;
    std::vector<UpgradeType> m_UpgradeOptions;
    std::mt19937 m_Random{ std::random_device{}() };
};
