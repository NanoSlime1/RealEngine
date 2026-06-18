#include <iostream>

#include "Core/Engine.h"

int main()
{
    WindowSettings windowSettings;
    windowSettings.Title = "Real Engine 3D";
    windowSettings.Width = 1280;
    windowSettings.Height = 720;

    Engine engine(windowSettings);

    if (engine.Initialize())
    {
        engine.Run();
    }

    return 0;
}