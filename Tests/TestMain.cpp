#include <cstdio>

#include "TestFramework.h"

int main()
{
    for (const Test::TestCase& test : Test::Registry())
    {
        std::printf("[RUN] %s\n", test.Name);
        test.Func();
    }

    std::printf("\n%zu tests, %d failed checks\n", Test::Registry().size(), Test::FailedChecks);

    // Non-zero exit code lets scripts and CI see that tests failed
    return Test::FailedChecks == 0 ? 0 : 1;
}
