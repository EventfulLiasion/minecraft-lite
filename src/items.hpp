#pragma once

static std::array<float, 3> colorFor(Block b) {
    switch (b) {
        case Grass: return {0.30f, 0.70f, 0.22f};
        case Dirt: return {0.45f, 0.27f, 0.12f};
        case Stone: return {0.48f, 0.48f, 0.47f};
        case Sand: return {0.80f, 0.70f, 0.42f};
        case Snow: return {0.88f, 0.93f, 0.96f};
        case Wood: return {0.43f, 0.25f, 0.10f};
        case Leaves: return {0.12f, 0.48f, 0.14f};
        case Poppy: return {0.85f, 0.10f, 0.08f};
        case Dandelion: return {0.95f, 0.85f, 0.12f};
        case ShortGrass: return {0.24f, 0.70f, 0.16f};
        case Fern: return {0.16f, 0.54f, 0.16f};
        case AzureBluet: return {0.92f, 0.92f, 0.82f};
        case OxeyeDaisy: return {0.96f, 0.94f, 0.78f};
        case Cornflower: return {0.18f, 0.34f, 0.86f};
        case CraftingTable: return {0.58f, 0.36f, 0.18f};
        case WaterSource:
        case Water1:
        case Water2:
        case Water3:
        case Water4: return {0.12f, 0.34f, 0.88f};
        default: return {1, 0, 1};
    }
}

static constexpr std::array<Block, 9> HOTBAR = {Grass, Dirt, Stone, Sand, Snow, Wood, Leaves, Poppy, CraftingTable};

struct InventoryIcon {
    TextureId texture = TextureId::Dirt;
    std::array<float, 4> tint = {1.0f, 1.0f, 1.0f, 1.0f};
    bool filled = false;
};

struct HeldItem {
    InventoryIcon icon{};
    int inventorySlot = -1;
};

static TextureId iconTextureFor(Block b) {
    if (b == Grass) return TextureId::GrassTop;
    return textureFor(b, 2);
}

static int slotForBlock(Block b) {
    if (isPlant(b)) return 7;
    for (int i = 0; i < int(HOTBAR.size()); ++i) {
        if (HOTBAR[i] == b) return i;
    }
    return -1;
}
