#include "RenderSettingsPanel.h"

#include <imgui.h>

#include "Renderer/RenderSettings.h"

void RenderSettingsPanel::Draw(RenderSettings& settings)
{
    const ImVec2 origin = ImGui::GetMainViewport()->Pos;
    ImGui::SetNextWindowPos(ImVec2(origin.x + 10.0f, origin.y + 600.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Render Settings");

    ImGui::SeparatorText("Display");
    ImGui::Checkbox("VSync", &settings.VSync);
    ImGui::SameLine();
    ImGui::TextDisabled("off to see the real FPS");

    ImGui::SeparatorText("Tonemapping");
    ImGui::SliderFloat("Exposure", &settings.Exposure, 0.1f, 5.0f);

    ImGui::SeparatorText("Bloom");
    ImGui::SliderFloat("Threshold", &settings.BloomThreshold, 0.0f, 5.0f);
    ImGui::SliderFloat("Strength", &settings.BloomStrength, 0.0f, 3.0f);
    ImGui::SliderInt("Blur passes", &settings.BloomBlurPasses, 0, 10);

    if (ImGui::Button("Reset"))
    {
        settings = RenderSettings();
    }

    ImGui::End();
}
