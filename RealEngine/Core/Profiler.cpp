#include "Profiler.h"

#include <algorithm>
#include <cstring>

std::vector<Profiler::Record> Profiler::s_Records;
std::vector<int> Profiler::s_OpenScopes;
std::unordered_map<std::string, Profiler::Stats> Profiler::s_Stats;
std::vector<Profiler::Entry> Profiler::s_Entries;
std::vector<Profiler::GpuEntry> Profiler::s_GpuEntries;
std::vector<float> Profiler::s_FrameHistory;
int Profiler::s_FrameIndex = 0;
bool Profiler::s_IsPaused = false;

namespace
{
    // Each new frame moves the average 5% towards it, so numbers don't jump every frame
    constexpr float AverageBlend = 0.05f;
    // Max is shown for this many frames, then measured again
    constexpr int MaxWindowFrames = 120;
    constexpr size_t HistorySize = 240;
}

void Profiler::BeginFrame()
{
    s_Records.clear();
    s_OpenScopes.clear();
    BeginScope("Frame");
}

void Profiler::EndFrame()
{
    EndScope();

    if (s_IsPaused)
    {
        return;
    }

    ++s_FrameIndex;
    bool isNewWindow = s_FrameIndex % MaxWindowFrames == 0;

    s_Entries.clear();
    for (const Record& record : s_Records)
    {
        Stats& stats = s_Stats[record.Path];
        stats.AverageMs += (record.Milliseconds - stats.AverageMs) * AverageBlend;
        stats.WindowMaxMs = std::max(stats.WindowMaxMs, record.Milliseconds);
        if (isNewWindow)
        {
            stats.ShownMaxMs = stats.WindowMaxMs;
            stats.WindowMaxMs = 0.0f;
        }

        s_Entries.push_back({ record.Name, record.Depth, stats.AverageMs, stats.ShownMaxMs });
    }

    s_FrameHistory.push_back(s_Records.front().Milliseconds);
    if (s_FrameHistory.size() > HistorySize)
    {
        s_FrameHistory.erase(s_FrameHistory.begin());
    }
}

void Profiler::BeginScope(const char* name)
{
    Record record;
    record.Name = name;
    record.Depth = static_cast<int>(s_OpenScopes.size());
    record.Path = s_OpenScopes.empty() ? name : s_Records[s_OpenScopes.back()].Path + "/" + name;

    s_OpenScopes.push_back(static_cast<int>(s_Records.size()));
    s_Records.push_back(record);

    // Last, so building the record isn't measured
    s_Records.back().Start = Clock::now();
}

void Profiler::EndScope()
{
    Clock::time_point end = Clock::now();

    if (s_OpenScopes.empty())
    {
        return;
    }

    Record& record = s_Records[s_OpenScopes.back()];
    s_OpenScopes.pop_back();
    record.Milliseconds = std::chrono::duration<float, std::milli>(end - record.Start).count();
}

void Profiler::ReportGpuTime(const char* name, float milliseconds)
{
    if (s_IsPaused)
    {
        return;
    }

    for (GpuEntry& entry : s_GpuEntries)
    {
        if (std::strcmp(entry.Name, name) == 0)
        {
            entry.AverageMs += (milliseconds - entry.AverageMs) * AverageBlend;
            return;
        }
    }
    s_GpuEntries.push_back({ name, milliseconds });
}
