#pragma once

struct Chunk {
    int cx = 0, cz = 0;
    std::vector<Block> blocks;
    std::vector<Vertex> vertices;
    GLuint vao = 0, vbo = 0;
    GLsizei vertexCount = 0;
    bool uploaded = false;

    Chunk(int chunkX, int chunkZ) : cx(chunkX), cz(chunkZ), blocks(CHUNK_SIZE * CHUNK_SIZE * H, Air) {}
};

static int floorDiv(int a, int b) {
    int q = a / b;
    int r = a % b;
    return (r != 0 && ((r < 0) != (b < 0))) ? q - 1 : q;
}

static int floorMod(int a, int b) {
    int r = a % b;
    return r < 0 ? r + b : r;
}

static int localIdx(int x, int y, int z) { return (y * CHUNK_SIZE + z) * CHUNK_SIZE + x; }

static int64_t chunkKey(int cx, int cz) {
    return (int64_t(uint32_t(cx)) << 32) | uint32_t(cz);
}
