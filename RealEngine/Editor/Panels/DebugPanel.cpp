#include "DebugPanel.h"

#include <imgui.h>

#include "Scene/DirectionalLight.h"

void DebugPanel::Draw(DirectionalLight& sun)
{
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Debug");

    const ImGuiIO& io = ImGui::GetIO();
    ImGui::Text("FPS: %.1f (%.2f ms)", io.Framerate, 1000.0f / io.Framerate);
    ImGui::TextDisabled("Hold RMB to move the camera");

    ImGui::SeparatorText("Sun");
    ImGui::DragFloat3("Direction", &sun.Direction.x, 0.01f, -1.0f, 1.0f);
    ImGui::ColorEdit3("Color", &sun.Color.x);
    ImGui::SliderFloat("Intensity", &sun.Intensity, 0.0f, 5.0f);

    ImGui::End();
}
