#include "DebugPanel.h"

#include <imgui.h>

#include "Scene/DirectionalLight.h"
#include "Scene/PointLight.h"

void DebugPanel::Draw(DirectionalLight& sun, PointLight& pointLight)
{
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Debug");

    const ImGuiIO& io = ImGui::GetIO();
    ImGui::Text("FPS: %.1f (%.2f ms)", io.Framerate, 1000.0f / io.Framerate);
    ImGui::TextDisabled("Hold RMB to move the camera");

    // Both sections have "Color" and "Intensity", PushID keeps their ImGui IDs apart
    ImGui::PushID("Sun");
    ImGui::SeparatorText("Sun");
    ImGui::DragFloat3("Direction", &sun.Direction.x, 0.01f, -1.0f, 1.0f);
    ImGui::ColorEdit3("Color", &sun.Color.x);
    ImGui::SliderFloat("Intensity", &sun.Intensity, 0.0f, 5.0f);
    ImGui::PopID();

    ImGui::PushID("PointLight");
    ImGui::SeparatorText("Point Light");
    ImGui::DragFloat3("Position", &pointLight.Position.x, 0.05f);
    ImGui::ColorEdit3("Color", &pointLight.Color.x);
    ImGui::SliderFloat("Intensity", &pointLight.Intensity, 0.0f, 10.0f);
    ImGui::SliderFloat("Radius", &pointLight.Radius, 0.1f, 20.0f);
    ImGui::PopID();

    ImGui::End();
}
