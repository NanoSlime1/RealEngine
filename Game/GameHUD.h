#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "Upgrades.h"

enum class PauseMenuAction
{
    None,
    Resume,
    Restart,
    Quit
};

// Game UI on top of the scene. ImGui for now, kept in one class so it's easy to swap later
class GameHUD
{
public:
    void DrawStats(float health, float maxHealth, float survivedTime, int kills,
                   int level, float experience, float experienceToNextLevel);

    // Small bar over a world point, like over an enemy's head
    void DrawWorldHealthBar(const glm::mat4& viewProjection, const glm::vec3& worldPosition, float healthPart);

    // Returns the index of the picked upgrade, or -1 while nothing is picked
    int DrawUpgradeChoice(int level, const std::vector<UpgradeType>& options);

    // Returns true when Restart was pressed
    bool DrawGameOver(float survivedTime, int kills);

    PauseMenuAction DrawPauseMenu(float& musicVolume, float& soundVolume);
    
    bool ConsumeHover();

private:
    void TrackHover();

    unsigned int m_HoveredButton = 0;
    unsigned int m_HoveredThisFrame = 0;
};
