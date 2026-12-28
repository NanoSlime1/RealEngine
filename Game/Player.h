#pragma once

#include "Scene/GameObject.h"

class Camera;

class Player : public GameObject
{
public:
    Player();

    void Update(float deltaTime) override;

    // WASD moves relative to this camera
    void SetCamera(const Camera* camera) { m_Camera = camera; }
    void SetInputEnabled(bool enabled) { m_IsInputEnabled = enabled; }
    void SetAimTarget(const glm::vec3& target) { m_AimTarget = target; }

    void TakeDamage(float amount) { m_Health = glm::max(m_Health - amount, 0.0f); }
    void ResetHealth() { m_Health = m_MaxHealth; }
    void Heal(float amount) { m_Health = glm::min(m_Health + amount, m_MaxHealth); }
    bool IsDead() const { return m_Health <= 0.0f; }
    float GetHealth() const { return m_Health; }
    float GetMaxHealth() const { return m_MaxHealth; }
    void AddMaxHealth(float amount) { m_MaxHealth += amount; m_Health = m_MaxHealth; }

    float GetMovementSpeed() const { return m_MovementSpeed; }
    void SetMovementSpeed(float speed) { m_MovementSpeed = speed; }

    // Back to the start values for a new run
    void ResetStats();

private:
    void HandleMovement(float deltaTime);
    void HandleRotation(float deltaTime);

    float m_MovementSpeed = 5.0f;

    float m_MaxHealth = 100.0f;
    float m_Health = 100.0f;
    
    // Degrees per second
    float m_TurnSpeed = 720.0f;
    
    // The fence of the graveyard stands 50 m from the middle
    float m_ArenaHalfSize = 49.3f;
    glm::vec3 m_AimTarget = glm::vec3(0.0f);

    const Camera* m_Camera = nullptr;
    bool m_IsInputEnabled = true;
};
