#include "GpuProfiler.h"

#include <glad/glad.h>

#include "Core/Profiler.h"

GpuProfiler::~GpuProfiler()
{
    for (FrameQueries& frame : m_Frames)
    {
        for (Pass& pass : frame.Passes)
        {
            glDeleteQueries(1, &pass.BeginQuery);
            glDeleteQueries(1, &pass.EndQuery);
        }
    }
}

void GpuProfiler::BeginFrame()
{
    m_CurrentFrame = (m_CurrentFrame + 1) % FramesInFlight;
    FrameQueries& frame = m_Frames[m_CurrentFrame];

    // These queries were sent FramesInFlight frames ago
    for (int i = 0; i < frame.UsedCount; ++i)
    {
        const Pass& pass = frame.Passes[i];

        // Still not done, skip it instead of stalling the CPU
        GLint isAvailable = 0;
        glGetQueryObjectiv(pass.EndQuery, GL_QUERY_RESULT_AVAILABLE, &isAvailable);
        if (!isAvailable)
        {
            continue;
        }

        GLuint64 beginNs = 0;
        GLuint64 endNs = 0;
        glGetQueryObjectui64v(pass.BeginQuery, GL_QUERY_RESULT, &beginNs);
        glGetQueryObjectui64v(pass.EndQuery, GL_QUERY_RESULT, &endNs);
        Profiler::ReportGpuTime(pass.Name, static_cast<float>(endNs - beginNs) / 1000000.0f);
    }

    frame.UsedCount = 0;
}

void GpuProfiler::BeginPass(const char* name)
{
    FrameQueries& frame = m_Frames[m_CurrentFrame];
    if (frame.UsedCount == static_cast<int>(frame.Passes.size()))
    {
        Pass pass;
        glGenQueries(1, &pass.BeginQuery);
        glGenQueries(1, &pass.EndQuery);
        frame.Passes.push_back(pass);
    }

    Pass& pass = frame.Passes[frame.UsedCount];
    pass.Name = name;
    // The GPU writes its clock here when it reaches this point in the command queue
    glQueryCounter(pass.BeginQuery, GL_TIMESTAMP);
}

void GpuProfiler::EndPass()
{
    FrameQueries& frame = m_Frames[m_CurrentFrame];
    glQueryCounter(frame.Passes[frame.UsedCount].EndQuery, GL_TIMESTAMP);
    ++frame.UsedCount;
}
