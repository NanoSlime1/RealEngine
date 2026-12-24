#pragma once

class Engine;
class Camera;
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
    virtual void OnStop() {}

    Engine& GetEngine() { return *m_Engine; }

    Renderer& GetRenderer();
    GameObject& GetSceneRoot();
    ECS::EntityManager& GetEntityManager();
    void SetGameCamera(Camera* camera);
    bool IsEditorActive();
    const Camera& GetActiveCamera();
    void Quit();

private:
    friend class Engine;
    Engine* m_Engine = nullptr;
};
