#include "Raycast.h"

#include "GameObject.h"

bool RayIntersectsAABB(const glm::vec3& origin, const glm::vec3& direction, const AABB& box, float& outDistance)
{
    glm::vec3 stepsToMinPoint = (box.MinPoint - origin) / direction;
    glm::vec3 stepsToMaxPoint = (box.MaxPoint - origin) / direction;
    
    glm::vec3 entry = glm::min(stepsToMinPoint, stepsToMaxPoint);
    glm::vec3 exit = glm::max(stepsToMinPoint, stepsToMaxPoint);
    
    float tEntry = glm::max(glm::max(entry.x, entry.y), entry.z);
    float tExit = glm::min(glm::min(exit.x, exit.y), exit.z);
    
    if (tEntry <= tExit && tExit >= 0.0f)
    {
        outDistance = tEntry;
        return true;
    }
    
    return false;
}

void Raycast(const std::shared_ptr<GameObject>& object, const glm::mat4& parentMatrix, const glm::vec3& origin,
    const glm::vec3& direction, std::shared_ptr<GameObject>& outHit, float& closest)
{
    glm::mat4 world = parentMatrix * object->transform.GetModelMatrix();

    if (object->GetMesh() || object->GetLight())
    {
        // A light has no mesh, the box is a bit bigger than its marker
        AABB box = object->GetMesh() ? object->GetMesh()->GetBoundingBox() : AABB{ glm::vec3(-0.15f), glm::vec3(0.15f) };

        glm::mat4 inverseWorld = glm::inverse(world);
        glm::vec3 localOrigin = glm::vec3(inverseWorld * glm::vec4(origin, 1.0f));
        // Not normalized, so the distance stays in world units
        glm::vec3 localDirection = glm::vec3(inverseWorld * glm::vec4(direction, 0.0f));

        float distance;
        // A negative distance means the ray starts inside the box
        if (RayIntersectsAABB(localOrigin, localDirection, box, distance)
            && distance >= 0.0f && distance < closest)
        {
            outHit = object;
            closest = distance;
        }
    }

    for (const auto& child : object->GetChildren())
    {
        Raycast(child, world, origin, direction, outHit, closest);
    }
}
