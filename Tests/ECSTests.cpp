#include "TestFramework.h"

#include "ECS/EntityManager.h"

namespace
{
    struct Position
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

    struct Velocity
    {
        float X = 0.0f;
        float Y = 0.0f;
    };
}

TEST(CreateEntity)
{
    ECS::EntityManager manager;

    ECS::Entity entity1 = manager.CreateEntity();
    ECS::Entity entity2 = manager.CreateEntity();
    ECS::Entity entity3 = manager.CreateEntity();

    CHECK(manager.IsAlive(entity1));
    CHECK(manager.IsAlive(entity2));
    CHECK(manager.IsAlive(entity3));
    
    CHECK(entity1 != entity2);
    CHECK(entity1 != entity3);
    CHECK(entity2 != entity3);
    
    CHECK(!entity1.IsNull());
    CHECK(!entity2.IsNull());
    CHECK(!entity3.IsNull());
}

TEST(AddAndGetComponent)
{
    ECS::EntityManager manager;

    ECS::Entity entity1 = manager.CreateEntity();
    
    manager.AddComponent<Position>(entity1, { 1.0f, 2.0f });
    
    CHECK(manager.HasComponent<Position>(entity1));
    CHECK(!manager.HasComponent<Velocity>(entity1)); 
    
    const Position& pos = manager.GetComponent<Position>(entity1);
    CHECK(Test::NearlyEqual(pos.X, 1.0f));
    CHECK(Test::NearlyEqual(pos.Y, 2.0f));
}

TEST(ForEachMovesPositions)
{
    ECS::EntityManager manager;

    ECS::Entity entity1 = manager.CreateEntity();
    ECS::Entity entity2 = manager.CreateEntity();
    
    manager.AddComponent<Position>(entity1, { 1.0f, 2.0f });
    
    manager.AddComponent<Position>(entity2, { 2.0f, 4.0f });
    manager.AddComponent<Velocity>(entity2, { -5.0f, -10.0f });
    
    manager.ForEach<Position, Velocity>([](Position& pos, Velocity& velocity)
    {
        pos.X += velocity.X;
        pos.Y += velocity.Y;
    });
    
    CHECK(manager.HasComponent<Position>(entity1));
    CHECK(!manager.HasComponent<Velocity>(entity1)); 
    
    CHECK(manager.HasComponent<Position>(entity2));
    CHECK(manager.HasComponent<Velocity>(entity2)); 
    
    const Position& pos1 = manager.GetComponent<Position>(entity1);
    CHECK(Test::NearlyEqual(pos1.X, 1.0f));
    CHECK(Test::NearlyEqual(pos1.Y, 2.0f));
    
    const Position& pos2 = manager.GetComponent<Position>(entity2);
    CHECK(Test::NearlyEqual(pos2.X, -3.0f));
    CHECK(Test::NearlyEqual(pos2.Y, -6.0f));
}

//For checking the swap-remove
TEST(DestroyMiddleEntity)
{
    ECS::EntityManager manager;

    ECS::Entity entity1 = manager.CreateEntity();
    ECS::Entity entity2 = manager.CreateEntity();
    ECS::Entity entity3 = manager.CreateEntity();
    
    manager.AddComponent<Position>(entity1, { 1.0f, 10.0f });
    manager.AddComponent<Position>(entity2, { 2.0f, 20.0f });
    manager.AddComponent<Position>(entity3, { 3.0f, 30.0f });
    
    manager.DestroyEntity(entity2);
    
    CHECK(manager.IsAlive(entity1));
    CHECK(!manager.IsAlive(entity2));
    CHECK(manager.IsAlive(entity3));
    
    const Position& pos1 = manager.GetComponent<Position>(entity1);
    CHECK(Test::NearlyEqual(pos1.X, 1.0f));
    CHECK(Test::NearlyEqual(pos1.Y, 10.0f));
    
    const Position& pos3 = manager.GetComponent<Position>(entity3);
    CHECK(Test::NearlyEqual(pos3.X, 3.0f));
    CHECK(Test::NearlyEqual(pos3.Y, 30.0f));
}

TEST(ReuseIndexNewGeneration)
{
    ECS::EntityManager manager;

    ECS::Entity old = manager.CreateEntity();
    
    manager.DestroyEntity(old);
    
    ECS::Entity fresh = manager.CreateEntity();
    
    CHECK(fresh.Index == old.Index);
    CHECK(fresh.Generation != old.Generation);
    
    CHECK(!manager.IsAlive(old));
    CHECK(manager.IsAlive(fresh));
}

TEST(RemoveComponentKeepsOthers)
{
    ECS::EntityManager manager;

    ECS::Entity entity1 = manager.CreateEntity();
    
    manager.AddComponent<Position>(entity1, {5.0f, 6.0f});
    manager.AddComponent<Velocity>(entity1, {10.0f, 20.0f});
    
    manager.RemoveComponent<Velocity>(entity1);
    
    CHECK(!manager.HasComponent<Velocity>(entity1));
    CHECK(manager.HasComponent<Position>(entity1));
    
    const Position& pos1 = manager.GetComponent<Position>(entity1);
    
    CHECK(Test::NearlyEqual(pos1.X, 5.0f));
    CHECK(Test::NearlyEqual(pos1.Y, 6.0f));
}

TEST(ParallelForEachGivesForEachIndices)
{
    ECS::EntityManager manager;

    // Two archetypes, so the index has to continue from one to the next
    for (int i = 0; i < 1000; ++i)
    {
        ECS::Entity entity = manager.CreateEntity();
        manager.AddComponent<Position>(entity, { static_cast<float>(i), 0.0f });
        if (i % 3 == 0)
        {
            manager.AddComponent<Velocity>(entity);
        }
    }

    std::vector<float> expected;
    manager.ForEach<Position>([&](Position& pos)
    {
        expected.push_back(pos.X);
    });

    std::vector<float> visited(expected.size(), -1.0f);
    manager.ParallelForEach<Position>([&](int index, Position& pos)
    {
        visited[index] = pos.X;
    });

    CHECK(visited == expected);
}
