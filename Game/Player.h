#pragma once

#include "Scene/GameObject.h"

class Player : public GameObject
{
public:
    Player();

    void Update(float deltaTime) override;
    
private:
    void HandleMovement(float deltaTime);

    float m_MovementSpeed = 10.0f;
};
