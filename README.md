# Minecraft Lite

A small C++ OpenGL/GLFW voxel terrain demo.

## Build

```powershell
cmake -S . -B build-vs -G "Visual Studio 17 2022" -A x64
cmake --build build-vs --config Release
.\build-vs\Release\minecraft_lite.exe
```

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
