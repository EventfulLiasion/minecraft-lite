#pragma once

enum Block : uint8_t {
    Air, Grass, Dirt, Stone, Sand, Snow, Wood, Leaves,
    Poppy, Dandelion, ShortGrass, Fern, AzureBluet, OxeyeDaisy, Cornflower, Seagrass, Kelp,
    CraftingTable, WaterSource, Water1, Water2, Water3, Water4
};
constexpr int CHUNK_SIZE = 16;
constexpr int H = 96;
constexpr int LOAD_RADIUS = 5;
constexpr int UNLOAD_RADIUS = 7;
constexpr uint32_t WORLD_SEED = 0xC0D3CAFEu;

// Terrain tuning knobs. The generation below blends plains, hills and mountains
// instead of switching abruptly, so these constants are the first place to tweak.
constexpr float MOUNTAIN_HEIGHT = 62.0f;
constexpr float MOUNTAIN_FREQUENCY = 0.010f;
constexpr float HILL_HEIGHT = 16.0f;
constexpr float HILL_FREQUENCY = 0.028f;
constexpr float PLAIN_HEIGHT = 5.0f;
constexpr float RAVINE_DEPTH = 34.0f;
constexpr float RAVINE_WIDTH = 0.055f;
constexpr float RAVINE_FREQUENCY = 0.018f;
// The ocean is a world-wide, immutable plane. Exposed low terrain is filled to
// this height, while enclosed caves are intentionally left dry.
constexpr int WATER_LEVEL = 16;

enum class TimeMode {
    Dynamic,
    PermanentDay,
    PermanentNight
};

constexpr float FULL_DAY_SECONDS = 20.0f * 60.0f;
constexpr float SUNRISE_SECONDS = 1.5f * 60.0f;
constexpr float DAY_SECONDS = 10.0f * 60.0f;
constexpr float SUNSET_SECONDS = 1.5f * 60.0f;
constexpr float NIGHT_SECONDS = 7.0f * 60.0f;
constexpr float DAY_AMBIENT = 1.16f;
constexpr float NIGHT_AMBIENT = 0.28f;
constexpr float SUNRISE_AMBIENT = 0.72f;
constexpr Vec3 DAY_SKY_COLOR = {0.49f, 0.68f, 0.98f};
constexpr Vec3 SUNRISE_SKY_COLOR = {0.95f, 0.50f, 0.30f};
constexpr Vec3 NIGHT_SKY_COLOR = {0.035f, 0.045f, 0.095f};
constexpr Vec3 DAY_FOG_COLOR = {0.63f, 0.78f, 0.96f};
constexpr Vec3 SUNRISE_FOG_COLOR = {0.90f, 0.58f, 0.38f};
constexpr Vec3 NIGHT_FOG_COLOR = {0.055f, 0.065f, 0.12f};

struct Vertex { float x, y, z, u, v, tintR, tintG, tintB, alpha, light; };
static std::array<float, 3> colorFor(Block b);
static bool isWater(Block b) { return b >= WaterSource && b <= Water4; }
static bool isPlant(Block b) { return b >= Poppy && b <= Kelp; }
static bool isSolid(Block b) { return b != Air && !isWater(b) && !isPlant(b); }
static bool isTargetable(Block b) { return isSolid(b) || isWater(b) || isPlant(b); }
static int waterLevel(Block b) { return b == WaterSource ? 0 : int(b) - int(Water1) + 1; }
static Block waterBlockForLevel(int level) {
    if (level <= 0) return WaterSource;
    if (level == 1) return Water1;
    if (level == 2) return Water2;
    if (level == 3) return Water3;
    return Water4;
}
static float waterSurfaceHeight(Block b) {
    if (b == WaterSource) return 1.0f;
    if (b == Water1) return 0.84f;
    if (b == Water2) return 0.68f;
    if (b == Water3) return 0.52f;
    if (b == Water4) return 0.36f;
    return 0.0f;
}
