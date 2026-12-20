#include "CrowdMovementSystem.h"

#include "Core/Profiler.h"
#include "ECS/EntityManager.h"
#include "GameComponents.h"
#include "Scene/Components.h"

#include <cmath>

void CrowdMovementSystem::Update(ECS::EntityManager& entityManager, const glm::vec3& playerPosition, float deltaTime)
{
    PROFILE_SCOPE("Crowd");

    {
        PROFILE_SCOPE("Rebuild Grid");
        RebuildGrid(entityManager);
    }
    {
        PROFILE_SCOPE("Update Velocities");
        UpdateVelocities(entityManager, playerPosition, deltaTime);
    }
    {
        PROFILE_SCOPE("Apply Velocities");
        ApplyVelocities(entityManager, deltaTime);
    }
    {
        PROFILE_SCOPE("Resolve Overlaps");
        ResolveOverlaps(entityManager);
    }
}

void CrowdMovementSystem::RebuildGrid(ECS::EntityManager& entityManager)
{
    m_Positions.clear();
    m_Entities.clear();
    m_Grid.Clear();

    entityManager.ForEach<Transform, Velocity, Enemy>([&](Transform& entityTransform, Velocity& velocity, Enemy& enemy)
    {
        m_Positions.push_back(entityTransform.Position);
        m_Entities.push_back(enemy.Self);
        m_Grid.Insert(static_cast<int>(m_Positions.size()) - 1, entityTransform.Position);
    });
}

void CrowdMovementSystem::UpdateVelocities(ECS::EntityManager& entityManager, const glm::vec3& playerPosition, float deltaTime)
{
    entityManager.ParallelForEach<Transform, Velocity, Enemy>([&](int index, Transform& entityTransform, Velocity& velocity, Enemy& enemy)
    {
        // One list per thread, a shared one would be filled by several threads at once
        thread_local std::vector<int> neighbors;
        m_Grid.QueryNeighbors(entityTransform.Position, neighbors);

        glm::vec3 separation(0.0f);
        for (int i : neighbors)
        {
            if (i == index)
            {
                continue;
            }

            glm::vec3 offset = entityTransform.Position - m_Positions[i];
            offset.y = 0.0f;
            float distance = glm::length(offset);

            if (distance > 0.0f && distance < SeparationRadius)
            {
                float push = 1.0f - distance / SeparationRadius;
                separation += (offset / distance) * push;
            }
        }

        glm::vec3 chase = playerPosition - entityTransform.Position;
        chase.y = 0.0f;
        
        // Enemies already next to the player stop pushing
        if (glm::length(chase) > StopDistance)
        {
            chase = glm::normalize(chase);
        }
        else
        {
            chase = glm::vec3(0.0f);
        }

        glm::vec3 desiredVelocity = (chase + separation * SeparationStrength) * enemy.Speed;
        
        // Change speed smoothly, no snapping
        float blend = glm::min(1.0f, 10.0f * deltaTime);
        velocity.Value = glm::mix(velocity.Value, desiredVelocity, blend);
    });
}

void CrowdMovementSystem::ApplyVelocities(ECS::EntityManager& entityManager, float deltaTime)
{
    // The grid is not rebuilt after this. Enemies move a few cm per frame, so its cells stay close enough,
    // only m_Positions gets the new positions
    entityManager.ParallelForEach<Transform, Velocity, Enemy>([&](int index, Transform& entityTransform, Velocity& velocity, Enemy& enemy)
    {
        entityTransform.Position += velocity.Value * deltaTime;
        m_Positions[index] = entityTransform.Position;

        // Skip tiny speeds, they make it flicker
        if (glm::length(glm::vec2(velocity.Value.x, velocity.Value.z)) > 0.05f)
        {
            entityTransform.Rotation.y = glm::degrees(std::atan2(velocity.Value.x, velocity.Value.z));
        }
    });
}

void CrowdMovementSystem::ResolveOverlaps(ECS::EntityManager& entityManager)
{
    entityManager.ParallelForEach<Transform, Velocity, Enemy>([&](int index, Transform& entityTransform, Velocity& velocity, Enemy& enemy)
    {
        thread_local std::vector<int> neighbors;
        const glm::vec3& position = m_Positions[index];
        m_Grid.QueryNeighbors(position, neighbors);

        glm::vec3 correction(0.0f);
        for (int i : neighbors)
        {
            if (i == index)
            {
                continue;
            }

            glm::vec3 offset = position - m_Positions[i];
            offset.y = 0.0f;
            float distance = glm::length(offset);

            if (distance > 0.0f && distance < MinDistance)
            {
                float overlap = MinDistance - distance;
                
                // Only a quarter, so it settles over a few frames and does not jump
                correction += (offset / distance) * (overlap * 0.25f);
            }
        }

        entityTransform.Position += correction;
    });
}
