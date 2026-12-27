# Minecraft Lite

A small C++ OpenGL/GLFW voxel terrain demo.

## Quick Start (Windows x64)

1. Extract the full GitHub ZIP.
2. In the extracted `minecraft-lite-main` folder, open PowerShell or Windows Terminal.
3. Copy and run:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .\Run-MinecraftLite.ps1
   ```

The game starts from the included executable. No compiler, CMake, Ninja, Visual Studio, MSYS2, or separate runtime DLLs are needed. Keep the `assets` folder in the extracted project folder.

## Build from source (optional)

To edit or rebuild the source in VS Code, install [MSYS2](https://www.msys2.org/) and open **MSYS2 UCRT64**. Visual Studio is not required. GLFW and GLAD are already included.

Update MSYS2 first. If it asks you to close the terminal, close it, reopen **MSYS2 UCRT64**, then run the package command:

```bash
pacman -Syu
```

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

Open the project folder in VS Code and install the recommended **C/C++** and **CMake Tools** extensions if prompted. Choose **Terminal → Run Task → Build and run Minecraft Lite**. The task runs the bundled game by default; to rebuild from source, rename or remove `bin/minecraft_lite.exe` first. The helper detects common MSYS2 locations and prints the exact package command if a tool is missing.

## Controls

Before entering the world, choose a time mode:

- `1`: Dynamic day/night cycle
- `2`: Permanent day
- `3`: Permanent night
- `Enter`: confirm selection

- `WASD`: fly/move
- `Mouse`: look around
- `Space`: up
- `Left Shift`: down
- `Left Ctrl`: faster movement
- `1-9`: select hotbar block
- `E`: open/close inventory view
- `Left Mouse`: break and collect targeted blocks
- `Right Mouse`: place selected block
- `Esc`: quit

Slot `9` places a water source. Water flows downward first, then spreads sideways with a short Minecraft-like falloff.

This version includes rolling procedural terrain, taller mountain ranges, carved underground caves, Faithful 32x-inspired textured blocks, grass/dirt/stone/sand/snow layers, simple tree generation, a few poppies, simple flowing water, break/place block interaction, face-culling mesh generation, basic directional lighting, crosshair, a 9-slot hotbar, and a 27-slot inventory overlay.

The day/night system supports dynamic 20-minute cycles, permanent day, permanent night, smooth sky/fog/ambient transitions, moving sun/moon billboards, and eight procedural moon phases.

## Textures

Only a small subset of PNG textures is loaded from `assets/textures/block/`:

- `grass_block_top.png`
- `grass_block_side.png`
- `dirt.png`
- `stone.png`
- `sand.png`
- `snow.png`
- `oak_log.png`
- `oak_log_top.png`
- `oak_leaves.png`
- `poppy.png`
- `water_still.png`

The game builds a small texture atlas at startup. It intentionally ignores Minecraft JSON models, metadata, sounds, fonts, entities, language files, mod folders, and the rest of the resource pack.

## Chunk System

The world is now split into deterministic 16x16 chunks. Chunks are generated from `WORLD_SEED` plus their world-space coordinates, so flying away and returning recreates the same terrain. The game loads chunks around the player and unloads chunks that are far away. Meshes are rebuilt when the loaded chunk set changes so chunk borders stay visually connected.

Mountains and caves are generated per chunk from world-space noise, so they continue across the infinite world instead of resetting inside each chunk.


