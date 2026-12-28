# RealEngine


A small game engine in C++20 and OpenGL 4.6, and a top-down survivors-style shooter built on top of it.

I started it to learn how engines work under the hood: rendering, an ECS, an editor and the game loop, without the help of a big engine like Unreal.

https://github.com/user-attachments/assets/50ed22b6-25b4-4996-9673-3865655e60f5



## Engine

**Rendering**
- Forward renderer with a directional light, point lights and soft shadows (shadow map + PCF)
- Normal and specular maps
- Instanced rendering: all entities with the same mesh and material are drawn in one call, matrices go through an SSBO
- Up to 16 point lights per frame without shadows, shared by lamps and bullets
- Model loading with Assimp and a binary model cache

![Lighting](Docs/lighting.gif)
![Normal maps](Docs/normals.gif)

**ECS**
- Archetype based: entities with the same set of components live together in tightly packed columns
- Entity handles with generations, so an old handle can't touch a reused entity
- Add/remove components at runtime, `ForEach<Ts...>` over all matching archetypes
- Unit tests with a tiny test framework (`Tests/`)

![ECS panel](Docs/ecs.gif)
<img width="1080" height="512" alt="image" src="https://github.com/user-attachments/assets/4169f6e8-bdeb-4986-874c-ebaa46a6a060" />



**Editor (Dear ImGui)**
- Dockable panels that can also be dragged out of the window
- Hierarchy, Inspector, sun settings, and an ECS panel that shows archetypes, entity counts and memory
- Free fly camera (F8), hide the whole editor (F1)
- The game can add its own panels to the editor
- Edit and Play modes: Stop restarts the game
- Click an object to select it, the selection gets an outline
- Move, rotate and scale the selected object with a gizmo (ImGuizmo)
- Add spheres, planes, models and point lights from the Add menu, delete them with Delete
- Save and load the scene

![Gizmo on a selected object](Docs/editor_gizmo.png)
![Adding a model from the Add menu](Docs/editor_add_menu.png)

https://github.com/user-attachments/assets/16bcc48e-a3f9-48f2-9d4e-5a71d965ecc1


## Game

A top-down shooter where the crowd keeps growing.

- Enemies spawn around the player, faster over time, and get more health the longer the run lasts
- Three enemy types: zombie, fast alien, slow and tough robot
- Crowd movement: enemies chase the player and push each other apart, neighbours are found through a spatial grid
- Aim with the mouse, bullets hit enemies through the same grid
- Experience gems, level-ups with a choice of three upgrades, health and magnet pickups
- HUD, game over and restart

https://github.com/user-attachments/assets/0e463d86-280d-4205-955f-976a0e98f5b6


## Problems I ran into

**FPS with a big crowd.** Each enemy was its own draw call, with a material bind and uniform lookups by name, twice per frame (shadow and main pass). Measuring Debug against Release and shrinking the window showed what was slow each time.

| Setup | Triangles per mesh | Vertices per mesh | Triangles per frame (shadow + main pass) | Debug FPS | Release FPS | What it showed |
|---|---|---|---|---|---|---|
| 10 000 backpacks, one draw call each | 67 907 | 203 721 | 1.36 billion | 3.6 | | the starting point |
| 10 000 spheres, one draw call each | 384 | 221 | 7.7 million | 10.8 | 40 | CPU bound: 20 000 draw calls |
| 10 000 spheres, instanced | 384 | 221 | 7.7 million | 52 | 144 (vsync) | one draw call per mesh |
| 10 000 backpacks, instanced | 67 907 | 203 721 | 1.36 billion | | 3.6 | GPU bound: too many triangles |
| 900 backpacks, instanced | 67 907 | 203 721 | 122 million | 35 | 35 | same in both, so GPU. Smaller window didn't help, so vertices |
| + merged identical vertices | 67 907 | 49 355 | 122 million | 99 | 102 | 4x fewer vertices, the vertex cache finally works |

**Spatial grid.** Pushing 900 enemies apart meant every enemy checked every other one, 810 000 checks per frame. The floor is split into 1x1 cells, and an enemy only checks its own cell and the 8 around it. Debug went from 40 to 100+ FPS, Release stays at 144. Bullets and enemy attacks use the same grid.

**The crowd didn't gather around the player.** It stayed off to one side even when I stood still. A debug window with the crowd's center and the sum of all forces showed that enemies wanted to move, but the overlap fix ate about 85% of it: each enemy moved right away, so the next pair compared a new position with an old one. Now all fixes are computed from one snapshot and applied at once.

**Pink zombies.** All Kenney models use one palette texture. The texture loader flips images and Assimp flipped UVs again, so models read colors from the wrong row. The flip is an option now, and the old model cache had to go.

**Jerky mouse look.** The mouse callback overwrote the offset instead of adding to it, so fast movement lost events.

**Glowing zombies.** Uniforms stay set between draws, so the bullets' glow leaked into the next material. Every material resets it now.

**Destroying entities inside ForEach.** Swap-remove moves another entity under the loop. Systems collect what to destroy and do it after the loop.

## Controls

| | |
|---|---|
| WASD | Move |
| Mouse | Aim |
| Left mouse button | Shoot |
| Mouse wheel | Zoom |
| F1 | Show / hide the editor |
| F8 | Free editor camera (hold right mouse button + WASD to fly) |
| Left click (editor) | Select an object |
| W / E / R (editor) | Gizmo: move, rotate, scale |
| Delete (editor) | Delete the selected added object |
| Esc | Quit |

## Building

Requirements: CMake 3.20+, a C++20 compiler (tested with Visual Studio 2022), a GPU with OpenGL 4.6.

```
cmake -S . -B build
cmake --build build --config Release --target Game
```

GLFW, GLM, stb, Assimp, Dear ImGui and ImGuizmo are downloaded by CMake on the first configure, so it takes a while. `Content/` is copied next to the executable on every build.

Run the tests:

```
cmake --build build --config Release --target ECSTests
```

## Project structure

```
RealEngine/      engine (static library)
  Core/          engine loop, window, input, camera
  ECS/           entities, archetypes, entity manager
  Renderer/      renderer, shaders, meshes, materials, buffers
  Editor/        ImGui layer and panels
  Scene/         scene objects, lights, components
Game/            the game (executable), its systems and HUD
Tests/           ECS unit tests
Content/         shaders, models, textures
```

## Credits

- [Mini Characters](https://kenney.nl/assets/mini-characters) by Kenney (CC0)
- Survival Guitar Backpack by Berk Gedik (CC BY 4.0)
- [GLFW](https://www.glfw.org/), [GLM](https://github.com/g-truc/glm), [stb](https://github.com/nothings/stb), [Assimp](https://github.com/assimp/assimp), [Dear ImGui](https://github.com/ocornut/imgui), [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo), [glad](https://glad.dav1d.de/)
