#pragma once

#include <cmath>
#include <cstdio>
#include <vector>

namespace Test
{
    inline int FailedChecks = 0;

    struct TestCase
    {
        const char* Name = "";
        void (*Func)() = nullptr;
    };
    
    inline std::vector<TestCase>& Registry()
    {
        static std::vector<TestCase> registry;
        return registry;
    }

    struct Registrar
    {
        Registrar(const char* name, void (*func)())
        {
            Registry().push_back({ name, func });
        }
    };

    // Floats are not exact, so compare with a small tolerance
    inline bool NearlyEqual(float a, float b, float tolerance = 0.0001f)
    {
        return std::abs(a - b) <= tolerance;
    }
}

#define CHECK(expr)                                                         \
    do                                                                      \
    {                                                                       \
        if (!(expr))                                                        \
        {                                                                   \
            std::printf("FAILED: %s (%s:%d)\n", #expr, __FILE__, __LINE__); \
            Test::FailedChecks++;                                           \
        }                                                                   \
    } while (false)
    
#define TEST(Name)                                                \
    void Test_##Name();                                           \
    static Test::Registrar Registrar_##Name(#Name, Test_##Name);  \
    void Test_##Name()
