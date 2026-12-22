#include "GameHUD.h"

#include <imgui.h>

namespace
{
    // HUD windows: no title, can't move or dock, not saved to imgui.ini
    constexpr ImGuiWindowFlags HudFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize
        | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings
        | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;

    void DrawTime(float seconds)
    {
        int minutes = static_cast<int>(seconds) / 60;
        int restSeconds = static_cast<int>(seconds) % 60;
        ImGui::Text("Time: %02d:%02d", minutes, restSeconds);
    }
}

void GameHUD::DrawStats(float health, float maxHealth, float survivedTime, int kills,
                        int level, float experience, float experienceToNextLevel)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    // Bottom left corner
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 20.0f, viewport->WorkPos.y + viewport->WorkSize.y - 20.0f),
                            ImGuiCond_Always, ImVec2(0.0f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.5f);
    ImGui::Begin("##HUD", nullptr, HudFlags);

    float experiencePart = experienceToNextLevel > 0.0f ? experience / experienceToNextLevel : 0.0f;
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.2f, 0.5f, 0.95f, 1.0f));
    ImGui::ProgressBar(experiencePart, ImVec2(220.0f, 0.0f), "");
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::Text("Level %d", level);

    float healthPart = maxHealth > 0.0f ? health / maxHealth : 0.0f;
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.8f, 0.15f, 0.15f, 1.0f));
    ImGui::ProgressBar(healthPart, ImVec2(220.0f, 0.0f), "");
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::Text("%.0f / %.0f", health, maxHealth);

    DrawTime(survivedTime);
    ImGui::SameLine(0.0f, 30.0f);
    ImGui::Text("Kills: %d", kills);

    ImGui::End();
}

void GameHUD::DrawWorldHealthBar(const glm::mat4& viewProjection, const glm::vec3& worldPosition, float healthPart)
{
    glm::vec4 clip = viewProjection * glm::vec4(worldPosition, 1.0f);

    // Behind the camera
    if (clip.w <= 0.0f)
    {
        return;
    }

    // To -1..1, then to pixels. Screen Y goes down, so it's flipped
    glm::vec3 ndc = glm::vec3(clip) / clip.w;
    if (ndc.x < -1.0f || ndc.x > 1.0f || ndc.y < -1.0f || ndc.y > 1.0f)
    {
        return;
    }

    // Past the far plane, the enemy itself isn't drawn
    if (ndc.z > 1.0f)
    {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 center(viewport->Pos.x + (ndc.x * 0.5f + 0.5f) * viewport->Size.x,
                  viewport->Pos.y + (0.5f - ndc.y * 0.5f) * viewport->Size.y);

    constexpr float width = 30.0f;
    constexpr float height = 4.0f;
    ImVec2 min(center.x - width * 0.5f, center.y - height * 0.5f);
    ImVec2 max(center.x + width * 0.5f, center.y + height * 0.5f);
    ImVec2 filledMax(min.x + width * glm::clamp(healthPart, 0.0f, 1.0f), max.y);

    // Background draw list: under the editor panels, over the scene
    ImDrawList* drawList = ImGui::GetBackgroundDrawList(const_cast<ImGuiViewport*>(viewport));
    drawList->AddRectFilled(min, max, IM_COL32(20, 20, 20, 200));
    drawList->AddRectFilled(min, filledMax, IM_COL32(200, 40, 40, 255));
}

int GameHUD::DrawUpgradeChoice(int level, const std::vector<UpgradeType>& options)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("##LevelUp", nullptr, HudFlags);

    ImGui::SetWindowFontScale(2.0f);
    ImGui::TextColored(ImVec4(0.3f, 0.7f, 1.0f, 1.0f), "LEVEL %d", level);
    ImGui::SetWindowFontScale(1.3f);
    ImGui::Text("Choose an upgrade");
    ImGui::Spacing();

    int picked = -1;
    for (int i = 0; i < static_cast<int>(options.size()); ++i)
    {
        // Same button text is possible, the ID keeps them apart
        ImGui::PushID(i);

        if (i > 0)
        {
            ImGui::SameLine();
        }

        ImGui::BeginGroup();
        if (ImGui::Button(GetUpgradeName(options[i]), ImVec2(200.0f, 60.0f)))
        {
            picked = i;
        }
        TrackHover();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 200.0f);
        ImGui::TextDisabled("%s", GetUpgradeDescription(options[i]));
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();

        ImGui::PopID();
    }

    ImGui::SetWindowFontScale(1.0f);
    ImGui::End();

    return picked;
}

bool GameHUD::DrawGameOver(float survivedTime, int kills)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    // Middle of the screen
    ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("##GameOver", nullptr, HudFlags);

    ImGui::SetWindowFontScale(2.5f);
    ImGui::TextColored(ImVec4(0.9f, 0.2f, 0.2f, 1.0f), "GAME OVER");
    ImGui::SetWindowFontScale(1.3f);

    ImGui::Spacing();
    DrawTime(survivedTime);
    ImGui::Text("Kills: %d", kills);
    ImGui::Spacing();

    bool restartPressed = ImGui::Button("Restart", ImVec2(-1.0f, 0.0f));
    TrackHover();

    ImGui::SetWindowFontScale(1.0f);
    ImGui::End();

    return restartPressed;
}

PauseMenuAction GameHUD::DrawPauseMenu(float& musicVolume, float& soundVolume)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("##Pause", nullptr, HudFlags);

    ImGui::SetWindowFontScale(2.5f);
    ImGui::Text("PAUSED");
    ImGui::SetWindowFontScale(1.3f);
    ImGui::Spacing();

    PauseMenuAction action = PauseMenuAction::None;
    if (ImGui::Button("Resume", ImVec2(-1.0f, 0.0f)))
    {
        action = PauseMenuAction::Resume;
    }
    TrackHover();
    if (ImGui::Button("Restart", ImVec2(-1.0f, 0.0f)))
    {
        action = PauseMenuAction::Restart;
    }
    TrackHover();
    if (ImGui::Button("Quit", ImVec2(-1.0f, 0.0f)))
    {
        action = PauseMenuAction::Quit;
    }
    TrackHover();
    ImGui::Spacing();
    ImGui::SliderFloat("Music", &musicVolume, 0.0f, 1.0f, "%.2f");
    ImGui::SliderFloat("Sounds", &soundVolume, 0.0f, 1.0f, "%.2f");
    ImGui::TextDisabled("Esc to resume");

    ImGui::SetWindowFontScale(1.0f);
    ImGui::End();

    return action;
}

void GameHUD::TrackHover()
{
    if (ImGui::IsItemHovered())
    {
        m_HoveredThisFrame = ImGui::GetItemID();
    }
}

bool GameHUD::ConsumeHover()
{
    bool isNewButton = m_HoveredThisFrame != 0 && m_HoveredThisFrame != m_HoveredButton;
    m_HoveredButton = m_HoveredThisFrame;
    m_HoveredThisFrame = 0;
    return isNewButton;
}
