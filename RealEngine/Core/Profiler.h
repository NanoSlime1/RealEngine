#pragma once

#include <chrono>
#include <string>
#include <unordered_map>
#include <vector>

// Measures how long named parts of a frame take on the CPU. Scopes can be nested.
// GPU times come from GpuProfiler, they are only stored here so one panel shows both
class Profiler
{
public:
    struct Entry
    {
        const char* Name = "";
        int Depth = 0;
        float AverageMs = 0.0f;
        float MaxMs = 0.0f;
    };

    struct GpuEntry
    {
        const char* Name = "";
        float AverageMs = 0.0f;
    };

    static void BeginFrame();
    static void EndFrame();

    static void BeginScope(const char* name);
    static void EndScope();

    static void ReportGpuTime(const char* name, float milliseconds);

    // Results of the last finished frame, in call order
    static const std::vector<Entry>& GetEntries() { return s_Entries; }
    static const std::vector<GpuEntry>& GetGpuEntries() { return s_GpuEntries; }
    static const std::vector<float>& GetFrameHistory() { return s_FrameHistory; }

    static void SetPaused(bool paused) { s_IsPaused = paused; }
    static bool IsPaused() { return s_IsPaused; }

private:
    using Clock = std::chrono::steady_clock;

    struct Record
    {
        const char* Name;
        int Depth;
        std::string Path;
        Clock::time_point Start;
        float Milliseconds = 0.0f;
    };

    struct Stats
    {
        float AverageMs = 0.0f;
        float WindowMaxMs = 0.0f;
        float ShownMaxMs = 0.0f;
    };

    static std::vector<Record> s_Records;
    static std::vector<int> s_OpenScopes;

    // Keyed by path like "Frame/Render/Shadows", so the same name can live under different parents
    static std::unordered_map<std::string, Stats> s_Stats;
    static std::vector<Entry> s_Entries;
    static std::vector<GpuEntry> s_GpuEntries;
    static std::vector<float> s_FrameHistory;

    static int s_FrameIndex;
    static bool s_IsPaused;
};

// Times the rest of the enclosing block
class ProfileScope
{
public:
    ProfileScope(const char* name) { Profiler::BeginScope(name); }
    ~ProfileScope() { Profiler::EndScope(); }

    ProfileScope(const ProfileScope&) = delete;
    ProfileScope& operator=(const ProfileScope&) = delete;
};

// __LINE__ gives each scope its own variable name, so two can sit in one function
#define PROFILE_CONCAT_INNER(a, b) a##b
#define PROFILE_CONCAT(a, b) PROFILE_CONCAT_INNER(a, b)
#define PROFILE_SCOPE(name) ProfileScope PROFILE_CONCAT(profileScope, __LINE__)(name)
