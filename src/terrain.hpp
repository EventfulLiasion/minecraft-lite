#pragma once

static float hash2(int x, int z, uint32_t seed = WORLD_SEED) {
    uint32_t n = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + seed * 2246822519u;
    n = (n ^ (n >> 13u)) * 1274126177u;
    return float(n ^ (n >> 16u)) / float(UINT32_MAX);
}

static float hash3(int x, int y, int z, uint32_t seed = WORLD_SEED) {
    uint32_t n = uint32_t(x) * 374761393u + uint32_t(y) * 2246822519u + uint32_t(z) * 668265263u + seed * 3266489917u;
    n = (n ^ (n >> 15u)) * 1274126177u;
    return float(n ^ (n >> 16u)) / float(UINT32_MAX);
}

static float smooth(float t) { return t * t * (3.0f - 2.0f * t); }

static float noise(float x, float z, uint32_t seed = WORLD_SEED) {
    int x0 = int(std::floor(x)), z0 = int(std::floor(z));
    float tx = smooth(x - float(x0)), tz = smooth(z - float(z0));
    float a = hash2(x0, z0, seed), b = hash2(x0 + 1, z0, seed);
    float c = hash2(x0, z0 + 1, seed), d = hash2(x0 + 1, z0 + 1, seed);
    float ab = a + (b - a) * tx;
    float cd = c + (d - c) * tx;
    return ab + (cd - ab) * tz;
}

static float noise3(float x, float y, float z, uint32_t seed = WORLD_SEED) {
    int x0 = int(std::floor(x)), y0 = int(std::floor(y)), z0 = int(std::floor(z));
    float tx = smooth(x - float(x0)), ty = smooth(y - float(y0)), tz = smooth(z - float(z0));
    float c000 = hash3(x0, y0, z0, seed), c100 = hash3(x0 + 1, y0, z0, seed);
    float c010 = hash3(x0, y0 + 1, z0, seed), c110 = hash3(x0 + 1, y0 + 1, z0, seed);
    float c001 = hash3(x0, y0, z0 + 1, seed), c101 = hash3(x0 + 1, y0, z0 + 1, seed);
    float c011 = hash3(x0, y0 + 1, z0 + 1, seed), c111 = hash3(x0 + 1, y0 + 1, z0 + 1, seed);
    float x00 = c000 + (c100 - c000) * tx;
    float x10 = c010 + (c110 - c010) * tx;
    float x01 = c001 + (c101 - c001) * tx;
    float x11 = c011 + (c111 - c011) * tx;
    float y0v = x00 + (x10 - x00) * ty;
    float y1v = x01 + (x11 - x01) * ty;
    return y0v + (y1v - y0v) * tz;
}

static float fbm(float x, float z, uint32_t seed = WORLD_SEED) {
    float amp = 0.5f, freq = 1.0f, sum = 0.0f;
    for (int i = 0; i < 5; ++i) {
        sum += noise(x * freq, z * freq, seed + uint32_t(i) * 1013u) * amp;
        freq *= 2.05f;
        amp *= 0.5f;
    }
    return sum;
}

static float fbm3(float x, float y, float z, uint32_t seed = WORLD_SEED) {
    float amp = 0.5f, freq = 1.0f, sum = 0.0f;
    for (int i = 0; i < 4; ++i) {
        sum += noise3(x * freq, y * freq, z * freq, seed + uint32_t(i) * 1597u) * amp;
        freq *= 2.0f;
        amp *= 0.5f;
    }
    return sum;
}

static bool shouldCarveCave(int wx, int y, int wz, int top) {
    if (y < 5 || y > top - 3) return false;
    float cave = fbm3(wx * 0.075f + 31.0f, y * 0.115f, wz * 0.075f - 47.0f, WORLD_SEED ^ 0x5A5A5A5Au);
    float chamber = fbm3(wx * 0.030f - 12.0f, y * 0.055f, wz * 0.030f + 80.0f, WORLD_SEED ^ 0xA53Cu);
    float detail = fbm3(wx * 0.170f, y * 0.210f + 9.0f, wz * 0.170f, WORLD_SEED ^ 0x13579BDFu);
    float verticalBias = 1.0f - std::abs(float(y) - 22.0f) / 30.0f;
    float density = cave + std::max(0.0f, chamber - 0.56f) * 0.75f + verticalBias * 0.07f;
    return density > 0.61f && detail > 0.34f;
}

static float smootherStep(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

struct TerrainColumn {
    int top = 0;
    float ravine = 0.0f;
};

static TerrainColumn terrainColumnAt(int wx, int wz) {
    float x = float(wx), z = float(wz);

    // Large low-frequency masks decide whether an area is plain, hilly or mountainous.
    // Smoothstep-style blending keeps the transitions broad and natural.
    float continent = fbm(x * 0.0045f + 40.0f, z * 0.0045f - 80.0f);
    float mountainMask = smootherStep((continent - 0.43f) * 2.4f);
    float hillMask = smootherStep((fbm(x * 0.0085f - 160.0f, z * 0.0085f + 20.0f) - 0.22f) * 1.8f);

    float plains = 12.0f + fbm(x * 0.014f, z * 0.014f) * PLAIN_HEIGHT;
    float hills = plains + std::pow(fbm(x * HILL_FREQUENCY + 100.0f, z * HILL_FREQUENCY - 40.0f), 1.18f) * HILL_HEIGHT;

    // Ridged noise gives mountains steep silhouettes without making all terrain noisy.
    float ridgeA = 1.0f - std::abs(fbm(x * MOUNTAIN_FREQUENCY + 220.0f, z * MOUNTAIN_FREQUENCY - 15.0f) * 2.0f - 1.0f);
    float ridgeB = 1.0f - std::abs(fbm(x * 0.017f - 95.0f, z * 0.017f + 215.0f) * 2.0f - 1.0f);
    float ridge = std::max(std::pow(std::clamp(ridgeA, 0.0f, 1.0f), 1.45f),
                           std::pow(std::clamp(ridgeB, 0.0f, 1.0f), 2.2f) * 0.72f);
    float cliffMask = smootherStep((fbm(x * 0.026f + 77.0f, z * 0.026f - 144.0f) - 0.48f) * 4.2f) * mountainMask;
    float mountainDetail = fbm(x * 0.035f - 55.0f, z * 0.035f + 170.0f) * 9.0f;
    float mountains = hills + ridge * MOUNTAIN_HEIGHT + cliffMask * 18.0f + mountainDetail;

    float blended = plains;
    blended = blended * (1.0f - hillMask) + hills * hillMask;
    blended = blended * (1.0f - mountainMask) + mountains * mountainMask;

    // Ravines are generated from a winding ridge field. Near the center line,
    // terrain is cut deeply; near the edges the cut fades out into steep walls.
    float warpX = (noise(x * 0.0045f + 300.0f, z * 0.0045f) - 0.5f) * 8.0f;
    float warpZ = (noise(x * 0.0045f - 90.0f, z * 0.0045f + 110.0f) - 0.5f) * 8.0f;
    float ravineField = std::abs(noise((x + warpX) * RAVINE_FREQUENCY + 700.0f,
                                       (z + warpZ) * RAVINE_FREQUENCY - 250.0f) * 2.0f - 1.0f);
    float widthVariation = 0.45f + noise(x * 0.018f - 15.0f, z * 0.018f + 88.0f) * 1.20f;
    float ravine = 1.0f - smootherStep((ravineField - RAVINE_WIDTH * widthVariation) / (RAVINE_WIDTH * (2.2f + widthVariation)));
    ravine = std::clamp(ravine, 0.0f, 1.0f);

    float floorNoise = fbm(x * 0.060f + 11.0f, z * 0.060f - 19.0f) * 4.0f;
    blended -= ravine * (RAVINE_DEPTH + floorNoise);

    TerrainColumn column;
    column.top = std::clamp(int(blended), 5, H - 10);
    column.ravine = ravine;
    return column;
}

