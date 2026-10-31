#pragma once

class Engine;
class Renderer;
class GameObject;

namespace ECS
{
    class EntityManager;
}

class Game
{
public:
    virtual ~Game() = default;

    virtual void OnStart() {}
    virtual void OnUpdate(float deltaTime) {}

    Engine& GetEngine() { return *m_Engine; }

    Renderer& GetRenderer();
    GameObject& GetSceneRoot();
    ECS::EntityManager& GetEntityManager();

private:
    friend class Engine;
    Engine* m_Engine = nullptr;
};
