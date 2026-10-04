#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <typeinfo>
#include <vector>

namespace ECS
{
    using ComponentTypeId = uint32_t;

    struct ComponentInfo
    {
        size_t Size = 0;
        size_t Alignment = 0;
        const char* Name = "";
    };
    
    namespace Detail
    {
        // inline: the function is in header, so every .cpp file gets a copy of it
        inline std::vector<ComponentInfo>& ComponentRegistry()
        {
            static std::vector<ComponentInfo> registry;
            return registry;
        }

        template <typename T>
        ComponentTypeId RegisterComponent()
        {
            std::vector<ComponentInfo>& registry = ComponentRegistry();
            registry.push_back({ sizeof(T), alignof(T), typeid(T).name() });
            
            return static_cast<ComponentTypeId>(registry.size() - 1);
        }
    }
    
    template <typename T>
    ComponentTypeId GetComponentTypeId()
    {
        static_assert(std::is_trivially_copyable_v<T>, "Components must be copyable");

        // Registers each type once, later calls return the same id
        static const ComponentTypeId id = Detail::RegisterComponent<T>();
        return id;
    }

    // inline: the function is in header, so every .cpp file gets a copy of it
    inline const ComponentInfo& GetComponentInfo(ComponentTypeId id)
    {
        return Detail::ComponentRegistry()[id];
    }
}