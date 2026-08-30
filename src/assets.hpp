#pragma once

struct BlockHit {
    bool hit = false;
    int x = 0, y = 0, z = 0;
    int placeX = 0, placeY = 0, placeZ = 0;
    Block block = Air;
};

struct UvRect {
    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
};

enum class TextureId : uint8_t {
    GrassTop, GrassSide, Dirt, Stone, Sand, Snow, OakLogSide, OakLogTop, OakLeaves,
    Poppy, Dandelion, ShortGrass, Fern, AzureBluet, OxeyeDaisy, Cornflower, Seagrass, Kelp,
    CraftingTableTop, CraftingTableSide, CraftingTableFront,
    Water, IronPickaxe, IronAxe, IronSword, IronShovel, Count
};

struct TextureAtlas {
    GLuint id = 0;
    int tileSize = 32;
    int columns = 1;
    int rows = 1;
    std::array<UvRect, size_t(TextureId::Count)> uv{};

    void destroy() {
        if (id) glDeleteTextures(1, &id);
        id = 0;
    }
};

static TextureAtlas gAtlas;

static std::filesystem::path executableDirectory() {
#ifdef _WIN32
    char path[MAX_PATH]{};
    DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (length > 0 && length < MAX_PATH) return std::filesystem::path(path).parent_path();
#endif
    return std::filesystem::current_path();
}

static std::string assetPathRelative(const std::filesystem::path& relative) {
    std::vector<std::filesystem::path> roots = {
        std::filesystem::current_path(),
        executableDirectory(),
        executableDirectory().parent_path(),
        executableDirectory().parent_path().parent_path()
    };

    for (const auto& root : roots) {
        std::filesystem::path candidate = root / relative;
        if (std::filesystem::exists(candidate)) return candidate.string();
    }

    // Return the simple relative path for a clear error message if the asset is genuinely missing.
    return relative.string();
}

static std::string assetPath(const char* name) {
    return assetPathRelative(std::filesystem::path("assets") / "textures" / "block" / name);
}

static std::string environmentAssetPath(const std::filesystem::path& relative) {
    return assetPathRelative(std::filesystem::path("assets") / "textures" / "environment" / relative);
}

static TextureId textureFor(Block b, int face) {
    if (b == Grass) {
        if (face == 2) return TextureId::GrassTop;
        if (face == 3) return TextureId::Dirt;
        return TextureId::GrassSide;
    }
    if (b == Dirt) return TextureId::Dirt;
    if (b == Stone) return TextureId::Stone;
    if (b == Sand) return TextureId::Sand;
    if (b == Snow) return TextureId::Snow;
    if (b == Wood) return (face == 2 || face == 3) ? TextureId::OakLogTop : TextureId::OakLogSide;
    if (b == Leaves) return TextureId::OakLeaves;
    if (b == Poppy) return TextureId::Poppy;
    if (b == Dandelion) return TextureId::Dandelion;
    if (b == ShortGrass) return TextureId::ShortGrass;
    if (b == Fern) return TextureId::Fern;
    if (b == AzureBluet) return TextureId::AzureBluet;
    if (b == OxeyeDaisy) return TextureId::OxeyeDaisy;
    if (b == Cornflower) return TextureId::Cornflower;
    if (b == Seagrass) return TextureId::Seagrass;
    if (b == Kelp) return TextureId::Kelp;
    if (b == CraftingTable) {
        if (face == 2) return TextureId::CraftingTableTop;
        if (face == 4) return TextureId::CraftingTableFront;
        return TextureId::CraftingTableSide;
    }
    if (isWater(b)) return TextureId::Water;
    return TextureId::Dirt;
}

static std::array<float, 4> tintFor(Block b, int face) {
    constexpr std::array<float, 4> plainsGreen = {0.46f, 0.84f, 0.24f, 1.0f};
    constexpr std::array<float, 4> leafGreen = {0.28f, 0.68f, 0.16f, 1.0f};
    constexpr std::array<float, 4> waterBlue = {0.14f, 0.36f, 0.92f, 0.68f};
    constexpr std::array<float, 4> white = {1.0f, 1.0f, 1.0f, 1.0f};

    // Minecraft grass side/top and leaves are tint-ready textures.
    // Keeping this in one helper makes it easy to swap in biome colors later.
    if (b == Leaves) return leafGreen;
    if (b == Grass && face == 2) return plainsGreen;
    if (b == ShortGrass || b == Fern || b == Seagrass || b == Kelp) return leafGreen;
    if (isWater(b)) return waterBlue;
    return white;
}

static bool loadTextureAtlas(TextureAtlas& atlas) {
    struct SourceTexture { TextureId id; const char* file; };
    const std::array<SourceTexture, size_t(TextureId::Count)> sources = {{
        {TextureId::GrassTop, "grass_block_top.png"},
        {TextureId::GrassSide, "grass_block_side.png"},
        {TextureId::Dirt, "dirt.png"},
        {TextureId::Stone, "stone.png"},
        {TextureId::Sand, "sand.png"},
        {TextureId::Snow, "snow.png"},
        {TextureId::OakLogSide, "oak_log.png"},
        {TextureId::OakLogTop, "oak_log_top.png"},
        {TextureId::OakLeaves, "oak_leaves.png"},
        {TextureId::Poppy, "poppy.png"},
        {TextureId::Dandelion, "dandelion.png"},
        {TextureId::ShortGrass, "short_grass.png"},
        {TextureId::Fern, "fern.png"},
        {TextureId::AzureBluet, "azure_bluet.png"},
        {TextureId::OxeyeDaisy, "oxeye_daisy.png"},
        {TextureId::Cornflower, "cornflower.png"},
        {TextureId::Seagrass, "seagrass.png"},
        {TextureId::Kelp, "kelp.png"},
        {TextureId::CraftingTableTop, "crafting_table_top.png"},
        {TextureId::CraftingTableSide, "crafting_table_side.png"},
        {TextureId::CraftingTableFront, "crafting_table_front.png"},
        {TextureId::Water, "water_still.png"},
        {TextureId::IronPickaxe, "iron_pickaxe.png"},
        {TextureId::IronAxe, "iron_axe.png"},
        {TextureId::IronSword, "iron_sword.png"},
        {TextureId::IronShovel, "iron_shovel.png"}
    }};

    atlas.columns = 6;
    atlas.rows = (int(sources.size()) + atlas.columns - 1) / atlas.columns;
    const int atlasW = atlas.columns * atlas.tileSize;
    const int atlasH = atlas.rows * atlas.tileSize;
    std::vector<unsigned char> pixels(size_t(atlasW) * size_t(atlasH) * 4, 0);

    for (size_t i = 0; i < sources.size(); ++i) {
        int w = 0, h = 0, channels = 0;
        std::string path = assetPath(sources[i].file);
        unsigned char* image = stbi_load(path.c_str(), &w, &h, &channels, 4);
        if (!image) {
            std::cerr << "Failed to load texture: " << path << "\n";
            return false;
        }
        int col = int(i) % atlas.columns;
        int row = int(i) / atlas.columns;
        for (int y = 0; y < atlas.tileSize; ++y) {
            for (int x = 0; x < atlas.tileSize; ++x) {
                int sx = std::min(x * w / atlas.tileSize, w - 1);
                int sy = std::min(y * h / atlas.tileSize, h - 1);
                size_t src = (size_t(sy) * size_t(w) + size_t(sx)) * 4;
                size_t dst = (size_t(row * atlas.tileSize + y) * size_t(atlasW) + size_t(col * atlas.tileSize + x)) * 4;
                pixels[dst + 0] = image[src + 0];
                pixels[dst + 1] = image[src + 1];
                pixels[dst + 2] = image[src + 2];
                pixels[dst + 3] = image[src + 3];
            }
        }
        stbi_image_free(image);

        float pad = 0.5f;
        atlas.uv[size_t(sources[i].id)] = {
            (col * atlas.tileSize + pad) / float(atlasW),
            (row * atlas.tileSize + pad) / float(atlasH),
            ((col + 1) * atlas.tileSize - pad) / float(atlasW),
            ((row + 1) * atlas.tileSize - pad) / float(atlasH)
        };
    }

    glGenTextures(1, &atlas.id);
    glBindTexture(GL_TEXTURE_2D, atlas.id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, atlasW, atlasH, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return true;
}
