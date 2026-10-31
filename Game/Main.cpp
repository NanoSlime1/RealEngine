#include <iostream>

#include "SurvivorsGame.h"
#include "Core/Engine.h"

int main()
{
    WindowSettings windowSettings;
    windowSettings.Title = "Game";
    windowSettings.Width = 1280;
    windowSettings.Height = 720;

    Engine engine(windowSettings);

    if (engine.Initialize())
    {
        engine.SetGame(std::make_unique<SurvivorsGame>());
        
        engine.Run();
    }

    return 0;
}