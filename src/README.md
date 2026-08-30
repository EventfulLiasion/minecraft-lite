# Source Map

This project is still built as one main translation unit, but the code is split by topic so changes are easier to find.

- `main.cpp`: application startup, OpenGL setup, game loop, input routing.
- `platform.hpp`: Windows/OpenGL/GLFW/STB includes and standard library includes.
- `math.hpp`: `Vec3`, `Mat4`, camera/view/projection math.
- `blocks.hpp`: block ids, world constants, block helper rules like water/plant/solid.
- `assets.hpp`: asset path lookup, texture atlas, texture/tint mapping.
- `chunk.hpp`: chunk storage and chunk-coordinate helpers.
- `terrain.hpp`: noise, cave checks, terrain height/ravine generation.
- `world.hpp`: chunk loading, block edits, meshing, raycasts, block placement, water updates.
- `items.hpp`: hotbar contents, inventory item icons, held item state.
- `rendering.hpp`: shader compilation helpers and shader source strings.
- `ui.hpp`: mouse look, front direction, hotbar/inventory/held-item rendering.
- `sky_time.hpp`: small wrapper that includes the sky/time modules below.
- `sky_shaders.hpp`: shader source strings for sun, moon, stars, and clouds.
- `time_system.hpp`: time-of-day state and day/night color interpolation.
- `sky_bodies.hpp`: sun and moon rendering.
- `sky_effects.hpp`: stars and clouds.
- `time_menu.hpp`: startup time mode selection menu.

Good first places to edit:

- Add a new block: `blocks.hpp`, `assets.hpp`, maybe `items.hpp`.
- Change terrain shape: `terrain.hpp`.
- Change block placement, breaking, raycasts, water, or mesh generation: `world.hpp`.
- Add or change inventory items: `items.hpp` and the input handling in `main.cpp`.
- Change HUD/inventory visuals: `ui.hpp`.
- Change day/night timing or colors: `time_system.hpp`.
- Change sun, moon, stars, or clouds: `sky_bodies.hpp` or `sky_effects.hpp`.
