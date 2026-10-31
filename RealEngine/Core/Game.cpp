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
