cmake_minimum_required(VERSION 3.20)
project(RealEngine CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# 1. Fetch GLFW
FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
)
FetchContent_MakeAvailable(glfw)

# 2. Fetch GLM
FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG        1.0.1
)
FetchContent_MakeAvailable(glm)

# 3. Fetch stb
FetchContent_Declare(
        stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG        master
)
FetchContent_MakeAvailable(stb)

# 4. Fetch Assimp
FetchContent_Declare(
        assimp
        GIT_REPOSITORY https://github.com/assimp/assimp.git
        GIT_TAG        v5.4.3
)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INJECT_DEBUG_POSTFIX OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(assimp)

# 5. Fetch Dear ImGui
FetchContent_Declare(
        imgui
        URL https://github.com/ocornut/imgui/archive/refs/tags/v1.91.5-docking.zip
)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC glfw)

# Source files
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
        "RealEngine/*.cpp"
        "RealEngine/*.h"
)

# Executable target
add_executable(RealEngine
        ${ENGINE_SOURCES}
        ThirdParty/glad/src/glad.c
)

# Includes
target_include_directories(RealEngine PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/RealEngine
        ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/glad/include
        ${stb_SOURCE_DIR}
        ${assimp_SOURCE_DIR}/include
        ${assimp_BINARY_DIR}/include
)

# Link Libraries
target_link_libraries(RealEngine PRIVATE glfw glm::glm assimp imgui)

# Post-build asset copying
add_custom_command(TARGET RealEngine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/RealEngine/Renderer/Shaders
        $<TARGET_FILE_DIR:RealEngine>/Shaders
)

add_custom_command(TARGET RealEngine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/Content
        $<TARGET_FILE_DIR:RealEngine>/Content
)