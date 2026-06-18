#pragma once

#include <string>
#include <glm/glm.hpp>

// Class responsible for loading, compiling, and managing OpenGL shaders
class Shader
{
public:
    // ID of the compiled shader program in OpenGL
    unsigned int ID;

    // Constructor reads and builds the shader from file paths
    Shader(const char* vertexPath, const char* fragmentPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // Activates the shader program for rendering
    void Use() const;

    // Utility uniform functions for passing data to GLSL shaders
    void SetBool(const std::string& name, bool value) const;
    void SetInt(const std::string& name, int value) const;
    void SetFloat(const std::string& name, float value) const;
    void SetVec3(const std::string& name, const glm::vec3& value) const;
    
    void SetMat4(const std::string& name, const glm::mat4& mat) const;

private:
    // Utility function for checking shader compilation/linking errors
    void CheckCompileErrors(unsigned int shader, const std::string& type);
};