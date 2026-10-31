#include "SurvivorsGame.h"

#include <iostream>

#include "Player.h"
#include "Core/Engine.h"
#include "Core/Utils/FileSystem.h"
#include "Renderer/Core/ModelLoader.h"
#include "Renderer/Core/Primitives.h"
#include "Scene/Components.h"

void SurvivorsGame::OnStart()
{
    Game::OnStart();

    m_Player = std::make_shared<Player>();
    
    std::shared_ptr<GameObject> model = ModelLoader::LoadModel(
        FileSystem::GetModelPath("Backpack/backpack.obj"), GetRenderer().GetDefaultShader());

    if (!model)
    {
        std::cout << "[ERROR] ModelLoader returned nullptr!" << std::endl;
    }
    else
    {
        m_Player->AddChild(model);
        GetSceneRoot().AddChild(m_Player);
    }

    CreateFloor();
    CreateEntities();
}

void SurvivorsGame::OnUpdate(float deltaTime)
{
    Game::OnUpdate(deltaTime);

    GetEntityManager().ForEach<Transform, Velocity>([&](Transform& transform, Velocity& velocity)
    {
        transform.Position += velocity.Value * deltaTime;
    });
}

void SurvivorsGame::CreateFloor()
{    
    auto floorMaterial = std::make_shared<Material>(GetRenderer().GetDefaultShader());
    floorMaterial->SetFloat("u_HasDiffuseMap", 0.0f);
    floorMaterial->SetFloat("u_HasSpecularMap", 0.0f);
    floorMaterial->SetFloat("u_HasNormalMap", 0.0f);
    floorMaterial->SetFloat("u_MixValue", 0.0f);

    auto floor = std::make_shared<GameObject>("Floor");
    floor->SetMesh(Primitives::CreatePlane(20.0f, glm::vec3(0.55f)));
    floor->SetMaterial(floorMaterial);
    floor->transform.Position.y = -1.75f; // bottom of the backpack model
    GetSceneRoot().AddChild(floor);
}

void SurvivorsGame::CreateUnitTypes()
{
    m_UnitTypes.resize(static_cast<size_t>(UnitTypeId::Count));

    UnitType& sphere = GetUnitType(UnitTypeId::Sphere);
    sphere.MeshAsset = Primitives::CreateSphere();
    sphere.MaterialAsset = std::make_shared<Material>(GetRenderer().GetInstancedShader());
    sphere.MaterialAsset->SetFloat("u_HasDiffuseMap", 0.0f);
    sphere.MaterialAsset->SetFloat("u_HasSpecularMap", 0.0f);
    sphere.MaterialAsset->SetFloat("u_HasNormalMap", 0.0f);
    sphere.MaterialAsset->SetFloat("u_MixValue", 0.0f);
    sphere.Speed = 1.0f;
}

void SurvivorsGame::CreateEntities()
{
    CreateUnitTypes();
    
    const UnitType& type = GetUnitType(UnitTypeId::Sphere);
    ECS::EntityManager& entityManager = GetEngine().GetEntityManager();

    float spacing = 1.5f;
    float scale = 0.3f;
    for (int x = 0; x < 30; ++x)
    {
        for (int z = 0; z < 30; ++z)
        {
            ECS::Entity unit = entityManager.CreateEntity();

            Transform unitTransform;
            unitTransform.Position = glm::vec3(x * spacing, -1.75f + scale, z * spacing);
            unitTransform.Scale = glm::vec3(scale);

            entityManager.AddComponent<Transform>(unit, unitTransform);
            entityManager.AddComponent<MeshRenderer>(unit, { type.MeshAsset.get(), type.MaterialAsset.get() });
            entityManager.AddComponent<Velocity>(unit, { glm::vec3(0.0f, 0.0f, type.Speed) });
        }
    }
}