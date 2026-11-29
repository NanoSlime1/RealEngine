#pragma once

#include <memory>
#include <vector>

#include "Core/Game.h"
#include "TopDownCameraController.h"
#include "UnitType.h"
#include "Systems/CrowdMovementSystem.h"
#include "Systems/EnemySpawnSystem.h"
#include "Systems/ProjectileSystem.h"

class Player;
class GameObject;

class SurvivorsGame : public Game
{
public:
    void OnStart() override;
    void OnUpdate(float deltaTime) override;

private:
    void CreateFloor();
    void CreateUnitTypes();
    void UpdatePlayerAim();
    void UpdateShooting(float deltaTime);

    UnitType& GetUnitType(UnitTypeId id) { return m_UnitTypes[static_cast<size_t>(id)]; }
    
    float FloorHeight = -1.75f;

    std::shared_ptr<Player> m_Player;
    std::vector<UnitType> m_UnitTypes;

    CrowdMovementSystem m_CrowdMovement;
    ProjectileSystem m_Projectiles;
    EnemySpawnSystem m_EnemySpawner;

    // Seconds between shots
    float m_FireInterval = 0.12f;
    float m_FireCooldown = 0.0f;
    // Where the player aims in the world
    glm::vec3 m_AimPoint = glm::vec3(0.0f);

    TopDownCameraController m_CameraController;
};
