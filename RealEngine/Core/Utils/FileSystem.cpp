#include "FileSystem.h"

namespace fs = std::filesystem;

// Base root directory for engine content
const fs::path FileSystem::s_ContentRoot = "Content";

std::string FileSystem::GetContentDir()
{
    return s_ContentRoot.string();
}

std::string FileSystem::GetTexturePath(const std::string& filename)
{
    return (s_ContentRoot / "Textures" / filename).string();
}

std::string FileSystem::GetShaderPath(const std::string& filename)
{
    return (s_ContentRoot / "Shaders" / filename).string();
}

std::string FileSystem::GetModelPath(const std::string& filename)
{
    return (s_ContentRoot / "Models" / filename).string();
}

std::string FileSystem::GetPath(const std::string& subPath)
{
    return (s_ContentRoot / subPath).string();
}