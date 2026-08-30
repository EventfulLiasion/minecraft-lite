#pragma once

class World {
public:
    void updateAround(Vec3 position) {
        int pcx = floorDiv(int(std::floor(position.x)), CHUNK_SIZE);
        int pcz = floorDiv(int(std::floor(position.z)), CHUNK_SIZE);
        bool movedChunk = !initialized || pcx != centerCx || pcz != centerCz;
        centerCx = pcx;
        centerCz = pcz;
        initialized = true;

        // Queue the desired area, nearest chunks first. Only a couple are
        // generated per frame, preventing a large terrain upload hitch when
        // the camera crosses a chunk boundary at speed.
        if (movedChunk || pendingChunks.empty()) {
            for (int dz = -LOAD_RADIUS; dz <= LOAD_RADIUS; ++dz) {
                for (int dx = -LOAD_RADIUS; dx <= LOAD_RADIUS; ++dx) {
                    if (dx * dx + dz * dz > LOAD_RADIUS * LOAD_RADIUS) continue;
                    int cx = pcx + dx, cz = pcz + dz;
                    int64_t key = chunkKey(cx, cz);
                    if (chunks.find(key) == chunks.end() && pendingKeys.insert(key).second)
                        pendingChunks.push_back({cx, cz});
                }
            }
            std::sort(pendingChunks.begin(), pendingChunks.end(), [pcx, pcz](const PendingChunk& a, const PendingChunk& b) {
                int adx = a.cx - pcx, adz = a.cz - pcz;
                int bdx = b.cx - pcx, bdz = b.cz - pcz;
                return adx * adx + adz * adz < bdx * bdx + bdz * bdz;
            });
        }

        std::vector<int64_t> remove;
        for (const auto& pair : chunks) {
            Chunk& c = *pair.second;
            int dx = c.cx - pcx, dz = c.cz - pcz;
            if (dx * dx + dz * dz > UNLOAD_RADIUS * UNLOAD_RADIUS) remove.push_back(pair.first);
        }
        for (int64_t key : remove) {
            destroyGpu(*chunks[key]);
            chunks.erase(key);
            pendingKeys.erase(key);
        }
        for (int64_t key : remove) {
            int cx = int(int32_t(key >> 32));
            int cz = int(int32_t(key));
            rebuildChunkAndNeighbors(cx, cz);
        }

        constexpr int CHUNKS_PER_FRAME = 2;
        for (int i = 0; i < CHUNKS_PER_FRAME && !pendingChunks.empty(); ++i) {
            PendingChunk next = pendingChunks.front();
            pendingChunks.erase(pendingChunks.begin());
            int64_t key = chunkKey(next.cx, next.cz);
            pendingKeys.erase(key);
            if (chunks.find(key) != chunks.end()) continue;
            int dx = next.cx - pcx, dz = next.cz - pcz;
            if (dx * dx + dz * dz > UNLOAD_RADIUS * UNLOAD_RADIUS) continue;
            auto chunk = std::make_unique<Chunk>(next.cx, next.cz);
            generateChunk(*chunk);
            chunks.emplace(key, std::move(chunk));
            rebuildChunkAndNeighbors(next.cx, next.cz);
        }
    }

    void draw() const {
        for (const auto& pair : chunks) {
            const Chunk& c = *pair.second;
            if (c.uploaded && c.vertexCount > 0) {
                glBindVertexArray(c.vao);
                glDrawArrays(GL_TRIANGLES, 0, c.vertexCount);
            }
        }
    }

    Block getBlock(int wx, int y, int wz) const {
        return getGlobal(wx, y, wz);
    }

    bool setBlock(int wx, int y, int wz, Block b) {
        if (y < 0 || y >= H) return false;
        int cx = floorDiv(wx, CHUNK_SIZE);
        int cz = floorDiv(wz, CHUNK_SIZE);
        Chunk* c = findChunk(cx, cz);
        if (!c) return false;
        int lx = floorMod(wx, CHUNK_SIZE);
        int lz = floorMod(wz, CHUNK_SIZE);
        if (getLocal(*c, lx, y, lz) == b) return false;
        setLocal(*c, lx, y, lz, b);
        rebuildChunkAndNeighbors(cx, cz);
        return true;
    }

    BlockHit raycast(Vec3 origin, Vec3 dir, float maxDistance = 8.0f) const {
        BlockHit result;
        int lastX = int(std::floor(origin.x));
        int lastY = int(std::floor(origin.y));
        int lastZ = int(std::floor(origin.z));
        for (float t = 0.0f; t <= maxDistance; t += 0.06f) {
            Vec3 p = origin + dir * t;
            int x = int(std::floor(p.x));
            int y = int(std::floor(p.y));
            int z = int(std::floor(p.z));
            Block b = getGlobal(x, y, z);
            if (isTargetable(b)) {
                result.hit = true;
                result.x = x; result.y = y; result.z = z;
                result.placeX = lastX; result.placeY = lastY; result.placeZ = lastZ;
                result.block = b;
                return result;
            }
            lastX = x; lastY = y; lastZ = z;
        }
        return result;
    }

    bool tickFluids() {
        struct Change { int x, y, z; Block b; };
        std::vector<Change> changes;
        const int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};

        for (const auto& pair : chunks) {
            const Chunk& c = *pair.second;
            for (int y = 1; y < H; ++y) {
                for (int lz = 0; lz < CHUNK_SIZE; ++lz) {
                    for (int lx = 0; lx < CHUNK_SIZE; ++lx) {
                        Block b = getLocal(c, lx, y, lz);
                        if (!isWater(b)) continue;
                        int wx = c.cx * CHUNK_SIZE + lx;
                        int wz = c.cz * CHUNK_SIZE + lz;
                        Block below = getGlobal(wx, y - 1, wz);
                        if (below == Air) {
                            changes.push_back({wx, y - 1, wz, waterBlockForLevel(std::min(waterLevel(b) + 1, 4))});
                            if (b != WaterSource) changes.push_back({wx, y, wz, Air});
                            continue;
                        }
                        if (isSolid(below) && waterLevel(b) < 4) {
                            Block next = waterBlockForLevel(waterLevel(b) + 1);
                            for (const auto& d : dirs) {
                                Block side = getGlobal(wx + d[0], y, wz + d[1]);
                                Block underSide = getGlobal(wx + d[0], y - 1, wz + d[1]);
                                if (side == Air && (isSolid(underSide) || isWater(underSide))) {
                                    changes.push_back({wx + d[0], y, wz + d[1], next});
                                }
                            }
                        }
                    }
                }
            }
        }

        bool changed = false;
        std::vector<int64_t> touched;
        for (const Change& change : changes) {
            if (changes.size() > 500 && touched.size() > 500) break;
            int cx = floorDiv(change.x, CHUNK_SIZE);
            int cz = floorDiv(change.z, CHUNK_SIZE);
            Chunk* c = findChunk(cx, cz);
            if (!c || change.y < 0 || change.y >= H) continue;
            int lx = floorMod(change.x, CHUNK_SIZE);
            int lz = floorMod(change.z, CHUNK_SIZE);
            Block current = getLocal(*c, lx, change.y, lz);
            if ((change.b == Air && isWater(current)) || (change.b != Air && current == Air)) {
                setLocal(*c, lx, change.y, lz, change.b);
                touched.push_back(chunkKey(cx, cz));
                changed = true;
            }
        }
        if (changed) rebuildTouched(touched);
        return changed;
    }

    size_t chunkCount() const { return chunks.size(); }
    size_t triangleCount() const {
        size_t total = 0;
        for (const auto& pair : chunks) total += pair.second->vertexCount / 3;
        return total;
    }

    void destroy() {
        for (auto& pair : chunks) destroyGpu(*pair.second);
        chunks.clear();
    }

private:
    struct PendingChunk { int cx, cz; };
    std::unordered_map<int64_t, std::unique_ptr<Chunk>> chunks;
    std::vector<PendingChunk> pendingChunks;
    std::unordered_set<int64_t> pendingKeys;
    int centerCx = 0, centerCz = 0;
    bool initialized = false;

    Chunk* findChunk(int cx, int cz) const {
        auto it = chunks.find(chunkKey(cx, cz));
        return it == chunks.end() ? nullptr : it->second.get();
    }

    Block getLocal(const Chunk& c, int x, int y, int z) const {
        if (x < 0 || x >= CHUNK_SIZE || z < 0 || z >= CHUNK_SIZE || y < 0 || y >= H) return Air;
        return c.blocks[localIdx(x, y, z)];
    }

    void setLocal(Chunk& c, int x, int y, int z, Block b) {
        if (x >= 0 && x < CHUNK_SIZE && z >= 0 && z < CHUNK_SIZE && y >= 0 && y < H) {
            c.blocks[localIdx(x, y, z)] = b;
        }
    }

    Block getGlobal(int wx, int y, int wz) const {
        if (y < 0 || y >= H) return Air;
        int cx = floorDiv(wx, CHUNK_SIZE);
        int cz = floorDiv(wz, CHUNK_SIZE);
        const Chunk* c = findChunk(cx, cz);
        if (!c) return Air;
        return getLocal(*c, floorMod(wx, CHUNK_SIZE), y, floorMod(wz, CHUNK_SIZE));
    }

    void maybeTree(Chunk& c, int lx, int y, int lz, int wx, int wz) {
        if (lx < 4 || lz < 4 || lx > CHUNK_SIZE - 5 || lz > CHUNK_SIZE - 5) return;
        if (hash2(wx * 7, wz * 9) > 0.955f) {
            int trunk = 4 + int(hash2(wx, wz) * 3.0f);
            for (int i = 1; i <= trunk; ++i) setLocal(c, lx, y + i, lz, Wood);
            for (int oy = trunk - 2; oy <= trunk + 1; ++oy) {
                int r = oy >= trunk ? 2 : 3;
                for (int dx = -r; dx <= r; ++dx)
                    for (int dz = -r; dz <= r; ++dz)
                        if (std::abs(dx) + std::abs(dz) + (oy == trunk + 1 ? 1 : 0) <= r + 1)
                            if (getLocal(c, lx + dx, y + oy, lz + dz) == Air) setLocal(c, lx + dx, y + oy, lz + dz, Leaves);
            }
        }
    }

    Block plantForPatch(int wx, int wz, float patch) const {
        float pick = hash2(wx / 5, wz / 5, WORLD_SEED ^ 0xF10A15u);
        float detail = hash2(wx * 19, wz * 23, WORLD_SEED ^ 0xF10A15u);

        // Broad patches choose the dominant plant, while per-block detail adds
        // a few neighboring variants so fields do not look stamped in a grid.
        if (patch > 0.73f) {
            if (pick < 0.34f) return Dandelion;
            if (pick < 0.58f) return Poppy;
            if (pick < 0.76f) return OxeyeDaisy;
            return Cornflower;
        }
        if (patch > 0.58f) {
            if (detail < 0.66f) return ShortGrass;
            if (detail < 0.86f) return Fern;
            return AzureBluet;
        }
        return detail < 0.72f ? ShortGrass : Fern;
    }

    void maybePlant(Chunk& c, int lx, int y, int lz, int wx, int wz) {
        if (getLocal(c, lx, y + 1, lz) != Air) return;

        float meadow = fbm(wx * 0.045f + 18.0f, wz * 0.045f - 73.0f, WORLD_SEED ^ 0x6A55B10Cu);
        float clump = fbm(wx * 0.110f - 91.0f, wz * 0.110f + 47.0f, WORLD_SEED ^ 0x6A55B10Cu);
        float scatter = hash2(wx * 37, wz * 41, WORLD_SEED ^ 0x6A55B10Cu);

        float density = meadow * 0.58f + clump * 0.34f + scatter * 0.08f;
        if (density < 0.47f) return;
        if (scatter < 0.22f && density < 0.68f) return;

        setLocal(c, lx, y + 1, lz, plantForPatch(wx, wz, meadow));
    }

    void maybeUnderwaterPlant(Chunk& c, int lx, int top, int lz, int wx, int wz) {
        // Keep vegetation underwater, with enough depth to avoid plants
        // poking through the ocean surface.
        if (top >= WATER_LEVEL - 1 || !isWater(getLocal(c, lx, top + 1, lz))) return;
        float patch = hash2(wx * 29, wz * 43, WORLD_SEED ^ 0xA0A051u);
        if (patch < 0.10f) {
            setLocal(c, lx, top + 1, lz, Seagrass);
        } else if (patch < 0.145f) {
            int height = std::min(2 + int(hash2(wx * 7, wz * 13, WORLD_SEED ^ 0xA0A051u) * 3.0f), WATER_LEVEL - top);
            for (int y = top + 1; y < top + height; ++y) setLocal(c, lx, y, lz, Kelp);
        }
    }

    void generateChunk(Chunk& c) {
        for (int lx = 0; lx < CHUNK_SIZE; ++lx) {
            for (int lz = 0; lz < CHUNK_SIZE; ++lz) {
                int wx = c.cx * CHUNK_SIZE + lx;
                int wz = c.cz * CHUNK_SIZE + lz;
                TerrainColumn terrain = terrainColumnAt(wx, wz);
                int top = terrain.top;
                float nx = wx * 0.035f, nz = wz * 0.035f;
                float biome = noise(nx * 0.25f + 100.0f, nz * 0.25f - 22.0f);
                // Keep beaches around the fixed waterline, independent of the
                // biome; this gives the new ocean a readable shoreline.
                Block surface = top <= WATER_LEVEL + 2 || (biome < 0.25f && top < 32)
                    ? Sand : (top > 45 ? Snow : Grass);
                int neighborMin = top;
                int neighborMax = top;
                const int slopeSamples[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
                for (const auto& d : slopeSamples) {
                    int nTop = terrainColumnAt(wx + d[0], wz + d[1]).top;
                    neighborMin = std::min(neighborMin, nTop);
                    neighborMax = std::max(neighborMax, nTop);
                }
                bool rockyCliff = (neighborMax - neighborMin >= 6 && top > 23) || (terrain.ravine > 0.62f && top > 15);
                if (rockyCliff && surface != Sand) surface = Stone;
                for (int y = 0; y <= top; ++y) {
                    Block b = Stone;
                    if (y == top) b = surface;
                    else if (y > top - 4 && !rockyCliff) b = surface == Sand ? Sand : Dirt;
                    setLocal(c, lx, y, lz, b);
                }
                for (int y = 5; y < top - 2; ++y) {
                    if (shouldCarveCave(wx, y, wz, top)) setLocal(c, lx, y, lz, Air);
                }

                // Flood only the open part of a low terrain column. Ravines
                // are height-map depressions, so their exposed floors fill to
                // sea level; caves carved below the solid surface stay dry.
                if (top < WATER_LEVEL) {
                    for (int y = top + 1; y <= WATER_LEVEL; ++y) {
                        setLocal(c, lx, y, lz, WaterSource);
                    }
                }

                bool underWater = top < WATER_LEVEL;
                if (underWater) maybeUnderwaterPlant(c, lx, top, lz, wx, wz);
                if (!underWater && surface == Grass && top < 38 && terrain.ravine < 0.35f) maybeTree(c, lx, top, lz, wx, wz);
                if (!underWater && surface == Grass && top < 40 && terrain.ravine < 0.32f) maybePlant(c, lx, top, lz, wx, wz);
            }
        }
    }

    void rebuildAndUploadAll() {
        for (auto& pair : chunks) {
            buildMesh(*pair.second);
            uploadMesh(*pair.second);
        }
        std::cout << "Loaded chunks: " << chunkCount() << ", visible triangles: " << triangleCount() << "\n";
    }

    void rebuildChunkAndNeighbors(int cx, int cz) {
        for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx)
                if (Chunk* chunk = findChunk(cx + dx, cz + dz)) {
                    buildMesh(*chunk);
                    uploadMesh(*chunk);
                }
    }

    void rebuildTouched(const std::vector<int64_t>& touched) {
        std::vector<int64_t> done;
        for (int64_t key : touched) {
            if (std::find(done.begin(), done.end(), key) != done.end()) continue;
            done.push_back(key);
            auto it = chunks.find(key);
            if (it == chunks.end()) continue;
            rebuildChunkAndNeighbors(it->second->cx, it->second->cz);
        }
    }

    void destroyGpu(Chunk& c) {
        if (c.vbo) glDeleteBuffers(1, &c.vbo);
        if (c.vao) glDeleteVertexArrays(1, &c.vao);
        c.vao = c.vbo = 0;
        c.uploaded = false;
        c.vertexCount = 0;
    }

    void uploadMesh(Chunk& c) {
        if (!c.vao) glGenVertexArrays(1, &c.vao);
        if (!c.vbo) glGenBuffers(1, &c.vbo);
        glBindVertexArray(c.vao);
        glBindBuffer(GL_ARRAY_BUFFER, c.vbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(c.vertices.size() * sizeof(Vertex)), c.vertices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(5 * sizeof(float)));
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(9 * sizeof(float)));
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glEnableVertexAttribArray(3);
        c.vertexCount = GLsizei(c.vertices.size());
        c.uploaded = true;
    }

    void addTexturedQuad(Chunk& c, const std::array<Vec3, 4>& p, Block b, TextureId texture, float light, int face) {
        UvRect uv = gAtlas.uv[size_t(texture)];
        auto tint = tintFor(b, face);
        const int order[6] = {0, 1, 2, 0, 2, 3};
        const std::array<std::array<float, 2>, 4> quadUv = {{{uv.u0, uv.v1}, {uv.u0, uv.v0}, {uv.u1, uv.v0}, {uv.u1, uv.v1}}};
        for (int i : order) {
            c.vertices.push_back({p[i].x, p[i].y, p[i].z, quadUv[i][0], quadUv[i][1], tint[0], tint[1], tint[2], tint[3], light});
        }
    }

    void addFace(Chunk& c, int wx, int y, int wz, Block b, const std::array<Vec3, 4>& p, float light, int face) {
        UvRect uv = gAtlas.uv[size_t(textureFor(b, face))];
        auto tint = tintFor(b, face);
        const int order[6] = {0, 1, 2, 0, 2, 3};
        const std::array<std::array<float, 2>, 4> faceUv = {{{uv.u0, uv.v1}, {uv.u0, uv.v0}, {uv.u1, uv.v0}, {uv.u1, uv.v1}}};
        for (int i : order) c.vertices.push_back({wx + p[i].x, y + p[i].y, wz + p[i].z, faceUv[i][0], faceUv[i][1], tint[0], tint[1], tint[2], tint[3], light});
    }

    float waterCornerHeight(int wx, int y, int wz, int ox, int oz, Block current) const {
        float h = waterSurfaceHeight(current);
        const int samples[3][2] = {{ox - 1, oz}, {ox, oz - 1}, {ox - 1, oz - 1}};
        for (const auto& s : samples) {
            Block n = getGlobal(wx + s[0], y, wz + s[1]);
            if (isWater(n)) h = std::max(h, waterSurfaceHeight(n));
        }
        return h;
    }

    void addWater(Chunk& c, int wx, int y, int wz, Block b) {
        TextureId tex = TextureId::Water;
        bool topOpen = !isWater(getGlobal(wx, y + 1, wz));
        bool falling = getGlobal(wx, y - 1, wz) == Air && b != WaterSource;
        float h00 = waterCornerHeight(wx, y, wz, 0, 0, b);
        float h01 = waterCornerHeight(wx, y, wz, 0, 1, b);
        float h11 = waterCornerHeight(wx, y, wz, 1, 1, b);
        float h10 = waterCornerHeight(wx, y, wz, 1, 0, b);

        // Sloped top surface. Source blocks are full-height; flowing blocks use
        // reduced heights and neighboring water to make smoother transitions.
        if (topOpen && !falling) {
            addTexturedQuad(c, {{{float(wx), y + h00, float(wz)},
                                {float(wx), y + h01, float(wz + 1)},
                                {float(wx + 1), y + h11, float(wz + 1)},
                                {float(wx + 1), y + h10, float(wz)}}}, b, tex, 1.02f, 2);
        }

        const int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
        for (const auto& d : dirs) {
            Block neighbor = getGlobal(wx + d[0], y, wz + d[1]);
            if (isWater(neighbor)) continue;
            if (!topOpen && neighbor != Air && !isPlant(neighbor)) continue;
            if (!topOpen && isWater(getGlobal(wx + d[0], y + 1, wz + d[1]))) continue;

            float bottom = topOpen ? float(y) : float(y) + 0.04f;
            if (d[0] == 1) addTexturedQuad(c, {{{float(wx + 1), bottom, float(wz)}, {float(wx + 1), y + h10, float(wz)}, {float(wx + 1), y + h11, float(wz + 1)}, {float(wx + 1), bottom, float(wz + 1)}}}, b, tex, 0.78f, 0);
            if (d[0] == -1) addTexturedQuad(c, {{{float(wx), bottom, float(wz + 1)}, {float(wx), y + h01, float(wz + 1)}, {float(wx), y + h00, float(wz)}, {float(wx), bottom, float(wz)}}}, b, tex, 0.70f, 1);
            if (d[1] == 1) addTexturedQuad(c, {{{float(wx + 1), bottom, float(wz + 1)}, {float(wx + 1), y + h11, float(wz + 1)}, {float(wx), y + h01, float(wz + 1)}, {float(wx), bottom, float(wz + 1)}}}, b, tex, 0.88f, 4);
            if (d[1] == -1) addTexturedQuad(c, {{{float(wx), bottom, float(wz)}, {float(wx), y + h00, float(wz)}, {float(wx + 1), y + h10, float(wz)}, {float(wx + 1), bottom, float(wz)}}}, b, tex, 0.66f, 5);
        }
    }

    void addPlant(Chunk& c, int wx, int y, int wz, Block b) {
        UvRect uv = gAtlas.uv[size_t(textureFor(b, 0))];
        auto tint = tintFor(b, 0);
        float height = (b == ShortGrass) ? 0.64f : (b == Fern || b == Seagrass ? 0.88f : (b == Kelp ? 1.02f : 0.82f));
        float width = (b == ShortGrass || b == Seagrass) ? 0.58f : 0.76f;
        float jitterX = (hash2(wx * 5, wz * 7, WORLD_SEED ^ 0xA11F10u) - 0.5f) * 0.14f;
        float jitterZ = (hash2(wx * 11, wz * 13, WORLD_SEED ^ 0xA11F10u) - 0.5f) * 0.14f;
        const float x = float(wx) + 0.5f + jitterX;
        const float yy = float(y);
        const float z = float(wz) + 0.5f + jitterZ;
        const float x0 = x - width * 0.5f, x1 = x + width * 0.5f;
        const float z0 = z - width * 0.5f, z1 = z + width * 0.5f;
        const std::array<Vec3, 8> p = {{
            {x0, yy, z0}, {x0, yy + height, z0}, {x1, yy + height, z1}, {x1, yy, z1},
            {x1, yy, z0}, {x1, yy + height, z0}, {x0, yy + height, z1}, {x0, yy, z1}
        }};
        const int quads[2][6] = {{0,1,2,0,2,3}, {4,5,6,4,6,7}};
        const std::array<std::array<float, 2>, 4> qUv = {{{uv.u0, uv.v1}, {uv.u0, uv.v0}, {uv.u1, uv.v0}, {uv.u1, uv.v1}}};
        for (const auto& quad : quads) {
            for (int n = 0; n < 6; ++n) {
                int pi = quad[n];
                int ui = n == 0 || n == 3 ? 0 : (n == 1 ? 1 : (n == 2 || n == 4 ? 2 : 3));
                c.vertices.push_back({p[pi].x, p[pi].y, p[pi].z, qUv[ui][0], qUv[ui][1], tint[0], tint[1], tint[2], tint[3], 1.0f});
            }
        }
    }

    void buildMesh(Chunk& c) {
        c.vertices.clear();
        const std::array<std::array<Vec3, 4>, 6> faces = {{
            {{{1,0,0},{1,1,0},{1,1,1},{1,0,1}}},
            {{{0,0,1},{0,1,1},{0,1,0},{0,0,0}}},
            {{{0,1,1},{1,1,1},{1,1,0},{0,1,0}}},
            {{{0,0,0},{1,0,0},{1,0,1},{0,0,1}}},
            {{{1,0,1},{1,1,1},{0,1,1},{0,0,1}}},
            {{{0,0,0},{0,1,0},{1,1,0},{1,0,0}}}
        }};
        const int dirs[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        const float lights[6] = {0.72f, 0.62f, 1.00f, 0.38f, 0.82f, 0.58f};
        for (int y = 0; y < H; ++y)
            for (int lz = 0; lz < CHUNK_SIZE; ++lz)
                for (int lx = 0; lx < CHUNK_SIZE; ++lx) {
                    Block b = getLocal(c, lx, y, lz);
                    if (b == Air) continue;
                    int wx = c.cx * CHUNK_SIZE + lx;
                    int wz = c.cz * CHUNK_SIZE + lz;
                    if (isWater(b)) {
                        addWater(c, wx, y, wz, b);
                        continue;
                    }
                    if (isPlant(b)) {
                        addPlant(c, wx, y, wz, b);
                        continue;
                    }
                    for (int f = 0; f < 6; ++f)
                        if (!isSolid(getGlobal(wx + dirs[f][0], y + dirs[f][1], wz + dirs[f][2])))
                            addFace(c, wx, y, wz, b, faces[f], lights[f], f);
                }
    }
};
