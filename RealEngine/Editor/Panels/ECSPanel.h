#pragma once

namespace ECS
{
    class EntityManager;
}

class ECSPanel
{
public:
    void Draw(const ECS::EntityManager& entityManager);
    
private:
    int m_SelectedArchetype = -1;
};
