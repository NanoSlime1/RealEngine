#pragma once

#include <memory>
#include <vector>

#include "Core/Game.h"
#include "UnitType.h"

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
    void CreateEntities();

    UnitType& GetUnitType(UnitTypeId id) { return m_UnitTypes[static_cast<size_t>(id)]; }

    std::shared_ptr<Player> m_Player;
    std::vector<UnitType> m_UnitTypes;
};
