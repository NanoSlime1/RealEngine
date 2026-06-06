#include <iostream>

#include "Core/Engine.h"

int main()
{
    Engine engine("Real Engine 3D", 1280, 720);

    if (engine.Initialize())
    {
        engine.Run();
    }

    return 0;
}