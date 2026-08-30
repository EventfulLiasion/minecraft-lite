#pragma once

class SkyEffectsRenderer {
public:
    bool create(GLuint shaderProgram) {
        program = shaderProgram;
        buildStars();
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        return true;
    }

    void destroy() {
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
        vbo = vao = 0;
    }

    void drawStars(const TimeRenderState& state, Vec3 camera, const Mat4& viewProj) {
        if (state.starAlpha <= 0.02f) return;
        std::vector<float> vertices;
        for (size_t i = 0; i < stars.size(); ++i) {
            Vec3 d = stars[i];
            float alpha = state.starAlpha * starBrightness[i];
            float size = 0.045f + starBrightness[i] * 0.075f;
            addBillboard(vertices, camera, camera + d * 210.0f, size, {1.0f, 1.0f, 1.0f, alpha});
        }
        drawVertices(vertices, viewProj, false);
    }

    void drawClouds(const TimeRenderState& state, Vec3 camera, const Mat4& viewProj) {
        std::vector<float> vertices;
        constexpr float cloudY = 72.0f;
        constexpr float cell = 12.0f;
        constexpr float half = 92.0f;
        // Wind carries the whole cloud layer diagonally across the world.
        float driftX = state.timeOfDay * 0.55f;
        float driftZ = state.timeOfDay * 0.18f;
        int minX = int(std::floor((camera.x - half + driftX) / cell));
        int maxX = int(std::floor((camera.x + half + driftX) / cell));
        int minZ = int(std::floor((camera.z - half + driftZ) / cell));
        int maxZ = int(std::floor((camera.z + half + driftZ) / cell));
        float shade = state.cloudShade;
        Vec3 cloudColor = {shade, shade, shade};
        float alpha = 0.52f - (1.0f - shade) * 0.16f;

        for (int cz = minZ; cz <= maxZ; ++cz) {
            for (int cx = minX; cx <= maxX; ++cx) {
                if (hash2(cx, cz, WORLD_SEED ^ 0xC10D5u) < 0.58f) continue;
                float baseX = cx * cell - driftX;
                float baseZ = cz * cell - driftZ;
                float r = hash2(cx * 3, cz * 5, WORLD_SEED ^ 0xC10D5u);
                addCloudBox(vertices, baseX, cloudY, baseZ, cell * (1.2f + r), 3.0f, cell * 0.55f, cloudColor, alpha);
                if (hash2(cx * 7, cz * 11, WORLD_SEED ^ 0xC10D5u) > 0.45f)
                    addCloudBox(vertices, baseX + cell * 0.45f, cloudY + 2.0f, baseZ + cell * 0.38f, cell * 0.85f, 3.0f, cell * 0.45f, cloudColor, alpha);
                if (hash2(cx * 13, cz * 17, WORLD_SEED ^ 0xC10D5u) > 0.64f)
                    addCloudBox(vertices, baseX - cell * 0.35f, cloudY + 1.0f, baseZ - cell * 0.28f, cell * 0.70f, 2.5f, cell * 0.35f, cloudColor, alpha);
            }
        }
        drawVertices(vertices, viewProj, true);
    }

private:
    GLuint program = 0, vao = 0, vbo = 0;
    std::vector<Vec3> stars;
    std::vector<float> starBrightness;

    void buildStars() {
        stars.clear();
        starBrightness.clear();
        // Uniformly cover the whole upper hemisphere, from horizon to zenith.
        // Keeping this sky-relative prevents the rotation step from leaving
        // sparse bands or temporarily moving stars beneath the horizon.
        for (int i = 0; i < 1400; ++i) {
            float a = hash2(i * 17, i * 31, WORLD_SEED ^ 0x57A95u) * 6.2831853f;
            float y = 0.025f + hash2(i * 43, i * 59, WORLD_SEED ^ 0x57A95u) * 0.97f;
            float r = std::sqrt(std::max(0.0f, 1.0f - y * y));
            stars.push_back(normalize({std::cos(a) * r, y, std::sin(a) * r}));
            starBrightness.push_back(0.45f + hash2(i * 71, i * 89, WORLD_SEED ^ 0x57A95u) * 0.55f);
        }
    }

    void pushVertex(std::vector<float>& v, Vec3 p, std::array<float, 4> c) {
        v.insert(v.end(), {p.x, p.y, p.z, c[0], c[1], c[2], c[3]});
    }

    void addBillboard(std::vector<float>& v, Vec3 camera, Vec3 center, float size, std::array<float, 4> color) {
        Vec3 toCamera = normalize(camera - center);
        Vec3 right = normalize(cross({0.0f, 1.0f, 0.0f}, toCamera));
        if (dot(right, right) < 0.001f) right = {1.0f, 0.0f, 0.0f};
        Vec3 up = normalize(cross(toCamera, right));
        Vec3 p0 = center - right * size - up * size;
        Vec3 p1 = center + right * size - up * size;
        Vec3 p2 = center + right * size + up * size;
        Vec3 p3 = center - right * size + up * size;
        pushVertex(v, p0, color); pushVertex(v, p1, color); pushVertex(v, p2, color);
        pushVertex(v, p0, color); pushVertex(v, p2, color); pushVertex(v, p3, color);
    }

    void addCloudBox(std::vector<float>& v, float x, float y, float z, float sx, float sy, float sz, Vec3 color, float alpha) {
        auto face = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d, float light) {
            std::array<float, 4> tint = {color.x * light, color.y * light, color.z * light, alpha};
            pushVertex(v, a, tint); pushVertex(v, b, tint); pushVertex(v, c, tint);
            pushVertex(v, a, tint); pushVertex(v, c, tint); pushVertex(v, d, tint);
        };
        // Six faces make each cloud a proper translucent voxel volume.
        face({x,y,z+sz},{x,y+sy,z+sz},{x+sx,y+sy,z+sz},{x+sx,y,z+sz},0.88f);
        face({x+sx,y,z},{x+sx,y+sy,z},{x,y+sy,z},{x,y,z},0.67f);
        face({x,y+sy,z},{x+sx,y+sy,z},{x+sx,y+sy,z+sz},{x,y+sy,z+sz},1.05f);
        face({x,y,z},{x,y,z+sz},{x+sx,y,z+sz},{x+sx,y,z},0.50f);
        face({x+sx,y,z+sz},{x+sx,y+sy,z+sz},{x+sx,y+sy,z},{x+sx,y,z},0.78f);
        face({x,y,z},{x,y+sy,z},{x,y+sy,z+sz},{x,y,z+sz},0.62f);
    }

    void drawVertices(const std::vector<float>& vertices, const Mat4& viewProj, bool depthTest) {
        if (vertices.empty()) return;
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program, "uMVP"), 1, GL_FALSE, viewProj.m);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(vertices.size() * sizeof(float)), vertices.data(), GL_DYNAMIC_DRAW);
        if (depthTest) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(vertices.size() / 7));
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }
};
