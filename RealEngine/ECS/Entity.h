#pragma once

#include <cstdint>

namespace ECS
{
    struct Entity
    {
        //UINT32_MAX used for null value
        uint32_t Index = UINT32_MAX;
        uint32_t Generation = 0;

        bool IsNull() const { return Index == UINT32_MAX; }
        bool operator==(const Entity&) const = default;
    };

    // Known at compile time, like the NULL
    constexpr Entity NullEntity{};
}