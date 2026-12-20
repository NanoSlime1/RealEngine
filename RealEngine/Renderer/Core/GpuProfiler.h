#pragma once

#include <vector>

// Times render passes on the GPU. A CPU timer can't do it: draw calls only queue work,
// the GPU runs it later. Results are read a few frames later, when the GPU has finished
class GpuProfiler
{
public:
    GpuProfiler() = default;
    ~GpuProfiler();

    GpuProfiler(const GpuProfiler&) = delete;
    GpuProfiler& operator=(const GpuProfiler&) = delete;

    // Reads finished results and starts a new frame
    void BeginFrame();

    // Passes follow each other, they are not nested
    void BeginPass(const char* name);
    void EndPass();

private:
    struct Pass
    {
        const char* Name = "";
        unsigned int BeginQuery = 0;
        unsigned int EndQuery = 0;
    };

    struct FrameQueries
    {
        std::vector<Pass> Passes;
        int UsedCount = 0;
    };

    // The GPU is usually 1-2 frames behind, 3 sets of queries are enough to never wait for it
    static constexpr int FramesInFlight = 3;
    FrameQueries m_Frames[FramesInFlight];
    int m_CurrentFrame = 0;
};

class GpuPassScope
{
public:
    GpuPassScope(GpuProfiler& profiler, const char* name)
        : m_Profiler(profiler)
    {
        m_Profiler.BeginPass(name);
    }

    ~GpuPassScope() { m_Profiler.EndPass(); }

    GpuPassScope(const GpuPassScope&) = delete;
    GpuPassScope& operator=(const GpuPassScope&) = delete;

private:
    GpuProfiler& m_Profiler;
};
