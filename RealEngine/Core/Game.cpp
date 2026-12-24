#include <glad/glad.h>
#include "Game.h"

#include "Core/Engine.h"

Renderer& Game::GetRenderer()
{
    return GetEngine().GetRenderer();
}

GameObject& Game::GetSceneRoot()
{
    return GetEngine().GetSceneRoot();
}

ECS::EntityManager& Game::GetEntityManager()
{
    return GetEngine().GetEntityManager();
}

void Game::SetGameCamera(Camera* camera)
{
    GetEngine().SetGameCamera(camera);
}

bool Game::IsEditorActive()
{
    return GetEngine().IsEditorActive();
}

const Camera& Game::GetActiveCamera()
{
    return GetEngine().GetActiveCamera();
}

void Game::Quit()
{
    GetEngine().Quit();
}
