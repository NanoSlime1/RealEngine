#include "ProfilerPanel.h"

#include <imgui.h>

#include "Core/Profiler.h"

void ProfilerPanel::Draw()
{
    const ImVec2 origin = ImGui::GetMainViewport()->Pos;
    ImGui::SetNextWindowPos(ImVec2(origin.x + 360.0f, origin.y + 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(420.0f, 520.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Profiler");

    bool isPaused = Profiler::IsPaused();
    if (ImGui::Checkbox("Pause", &isPaused))
    {
        Profiler::SetPaused(isPaused);
    }

    const std::vector<Profiler::Entry>& entries = Profiler::GetEntries();
    float frameMs = entries.empty() ? 0.0f : entries.front().AverageMs;
    ImGui::SameLine();
    ImGui::Text("Frame %.2f ms (%.0f FPS)", frameMs, frameMs > 0.0f ? 1000.0f / frameMs : 0.0f);

    // 0..33 ms: 60 FPS sits in the middle, spikes stand out
    const std::vector<float>& history = Profiler::GetFrameHistory();
    ImGui::PlotLines("##FrameTime", history.data(), static_cast<int>(history.size()), 0, nullptr, 0.0f, 33.3f, ImVec2(-1.0f, 70.0f));

    ImGui::SeparatorText("CPU");
    if (ImGui::BeginTable("CPU", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV))
    {
        ImGui::TableSetupColumn("Scope", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Avg ms", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("Max ms", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableSetupColumn("%", ImGuiTableColumnFlags_WidthFixed, 40.0f);
        ImGui::TableHeadersRow();

        for (const Profiler::Entry& entry : entries)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Indent(entry.Depth * 12.0f);
            ImGui::TextUnformatted(entry.Name);
            ImGui::Unindent(entry.Depth * 12.0f);

            ImGui::TableNextColumn();
            ImGui::Text("%.2f", entry.AverageMs);
            ImGui::TableNextColumn();
            ImGui::Text("%.2f", entry.MaxMs);
            ImGui::TableNextColumn();
            ImGui::Text("%.0f", frameMs > 0.0f ? entry.AverageMs / frameMs * 100.0f : 0.0f);
        }
        ImGui::EndTable();
    }

    ImGui::SeparatorText("GPU");
    if (ImGui::BeginTable("GPU", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV))
    {
        ImGui::TableSetupColumn("Pass", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Avg ms", ImGuiTableColumnFlags_WidthFixed, 60.0f);
        ImGui::TableHeadersRow();

        float totalMs = 0.0f;
        for (const Profiler::GpuEntry& entry : Profiler::GetGpuEntries())
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(entry.Name);
            ImGui::TableNextColumn();
            ImGui::Text("%.2f", entry.AverageMs);
            totalMs += entry.AverageMs;
        }

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("Total");
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%.2f", totalMs);
        ImGui::EndTable();
    }

    ImGui::TextDisabled("Measure in Release, Debug CPU times are much higher");

    ImGui::End();
}
