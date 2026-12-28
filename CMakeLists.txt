cmake_minimum_required(VERSION 3.20)
project(RealEngine CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Fetch GLFW
FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
)
FetchContent_MakeAvailable(glfw)

# Fetch GLM
FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG        1.0.1
)
FetchContent_MakeAvailable(glm)

# Fetch stb
FetchContent_Declare(
        stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG        master
)
FetchContent_MakeAvailable(stb)

# Fetch Assimp
FetchContent_Declare(
        assimp
        GIT_REPOSITORY https://github.com/assimp/assimp.git
        GIT_TAG        v5.4.3
)

set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INJECT_DEBUG_POSTFIX OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)

set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(assimp)

# Fetch Dear ImGui
FetchContent_Declare(
        imgui
        URL https://github.com/ocornut/imgui/archive/refs/tags/v1.91.5-docking.zip
)
FetchContent_MakeAvailable(imgui)

# Fetch ImGuizmo
FetchContent_Declare(
        imguizmo
        URL https://github.com/CedricGuillemet/ImGuizmo/archive/refs/tags/1.9.zip
        # no such folder: only download, skip the library's own CMakeLists
        SOURCE_SUBDIR none
)
FetchContent_MakeAvailable(imguizmo)

# Fetch miniaudio
FetchContent_Declare(
        miniaudio
        GIT_REPOSITORY https://github.com/mackron/miniaudio.git
        GIT_TAG        0.11.22
)
FetchContent_MakeAvailable(miniaudio)

add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
        ${imguizmo_SOURCE_DIR}/src/ImGuizmo.cpp
)
target_include_directories(imgui PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
        ${imguizmo_SOURCE_DIR}/src
)
target_link_libraries(imgui PUBLIC glfw)

# Source files
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
        "RealEngine/*.cpp"
        "RealEngine/*.h"
)

# Engine is a static library, the game links to it
add_library(RealEngine STATIC
        ${ENGINE_SOURCES}
        ThirdParty/glad/src/glad.c
)

# PUBLIC so the game sees engine headers and everything they include
target_include_directories(RealEngine PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/RealEngine
        ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/glad/include
        ${stb_SOURCE_DIR}
        ${miniaudio_SOURCE_DIR}
        ${assimp_SOURCE_DIR}/include
        ${assimp_BINARY_DIR}/include
)

target_link_libraries(RealEngine PUBLIC glfw glm::glm assimp imgui)

# Game executable
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS
        "Game/*.cpp"
        "Game/*.h"
)

add_executable(Game ${GAME_SOURCES})

target_include_directories(Game PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Game
)

target_link_libraries(Game PRIVATE RealEngine)

# shortcut: an absolute path, a build moved to another PC has no map. Copy Scenes next to the exe when shipping
target_compile_definitions(RealEngine PUBLIC SCENE_FILE="${CMAKE_CURRENT_SOURCE_DIR}/Scenes/graveyard.lvl")

add_custom_target(CopyContent ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/Content
        $<TARGET_FILE_DIR:Game>/Content
)
add_dependencies(Game CopyContent)

# Tests: console app with ECS only, no OpenGL or window
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
        "Tests/*.cpp"
        "Tests/*.h"
        "RealEngine/ECS/*.cpp"
        "RealEngine/ECS/*.h"
)

add_executable(ECSTests ${TEST_SOURCES})

target_include_directories(ECSTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/RealEngine
        ${CMAKE_CURRENT_SOURCE_DIR}/Tests
)