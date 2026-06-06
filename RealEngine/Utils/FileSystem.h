#pragma once

#include <string>
#include <filesystem>

class FileSystem
{
public:
    // Returns root content directory ("Content/")
    static std::string GetContentDir();

    // Returns path for textures ("Content/Textures/<filename>")
    static std::string GetTexturePath(const std::string& filename);

    // Returns path for shaders ("Content/Shaders/<filename>")
    static std::string GetShaderPath(const std::string& filename);

    // Returns path for 3D models ("Content/Models/<filename>")
    static std::string GetModelPath(const std::string& filename);

    // Generic function to build any relative subpath inside Content
    static std::string GetPath(const std::string& subPath);

private:
    static const std::filesystem::path s_ContentRoot;
};