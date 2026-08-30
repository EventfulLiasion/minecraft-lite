#pragma once

class SkyBodyRenderer {
public:
    bool create(GLuint shaderProgram) {
        program = shaderProgram;
        if (!buildTexture()) return false;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        return texture != 0;
    }

    void destroy() {
        if (texture) glDeleteTextures(1, &texture);
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
        texture = vbo = vao = 0;
    }

    void draw(const TimeRenderState& state, Vec3 camera, const Mat4& viewProj) {
        glUseProgram(program);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texture);
        glUniform1i(glGetUniformLocation(program, "uSkyBodies"), 1);
        glUniformMatrix4fv(glGetUniformLocation(program, "uMVP"), 1, GL_FALSE, viewProj.m);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);

        float t = state.timeOfDay;
        if (t <= SUNRISE_SECONDS + DAY_SECONDS + SUNSET_SECONDS) {
            float phase = t / (SUNRISE_SECONDS + DAY_SECONDS + SUNSET_SECONDS);
            float alpha = smootherStep(std::min(phase * 10.0f, (1.0f - phase) * 10.0f));
            drawBody(0, camera, arcDirection(phase), 10.5f, alpha);
        }
        if (t >= SUNRISE_SECONDS + DAY_SECONDS || t <= SUNRISE_SECONDS) {
            float moonSpan = SUNSET_SECONDS + NIGHT_SECONDS + SUNRISE_SECONDS;
            float moonT = t >= SUNRISE_SECONDS + DAY_SECONDS
                ? (t - (SUNRISE_SECONDS + DAY_SECONDS)) / moonSpan
                : (SUNSET_SECONDS + NIGHT_SECONDS + t) / moonSpan;
            float alpha = smootherStep(std::min(moonT * 8.0f, (1.0f - moonT) * 8.0f));
            drawBody(1 + state.moonPhase, camera, arcDirection(moonT), 13.0f, alpha);
        }
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }

private:
    GLuint program = 0, vao = 0, vbo = 0, texture = 0;
    static constexpr int tile = 32;
    static constexpr int tiles = 9;
    static constexpr float skyDistance = 145.0f;

    bool buildTexture() {
        const std::array<std::filesystem::path, tiles> files = {{
            std::filesystem::path("celestial") / "sun.png",
            std::filesystem::path("celestial") / "moon" / "full_moon.png",
            std::filesystem::path("celestial") / "moon" / "waning_gibbous.png",
            std::filesystem::path("celestial") / "moon" / "third_quarter.png",
            std::filesystem::path("celestial") / "moon" / "waning_crescent.png",
            std::filesystem::path("celestial") / "moon" / "new_moon.png",
            std::filesystem::path("celestial") / "moon" / "waxing_crescent.png",
            std::filesystem::path("celestial") / "moon" / "first_quarter.png",
            std::filesystem::path("celestial") / "moon" / "waxing_gibbous.png"
        }};

        std::vector<unsigned char> data(size_t(tile) * tile * tiles * 4, 0);
        for (int tileIndex = 0; tileIndex < tiles; ++tileIndex) {
            int w = 0, h = 0, channels = 0;
            std::string path = environmentAssetPath(files[size_t(tileIndex)]);
            unsigned char* image = stbi_load(path.c_str(), &w, &h, &channels, 4);
            if (!image) {
                std::cerr << "Failed to load sky texture: " << path << "\n";
                return false;
            }
            for (int y = 0; y < tile; ++y) {
                for (int x = 0; x < tile; ++x) {
                    int sx = std::min(x * w / tile, w - 1);
                    int sy = std::min(y * h / tile, h - 1);
                    size_t src = (size_t(sy) * size_t(w) + size_t(sx)) * 4;
                    size_t dst = (size_t(y) * size_t(tile * tiles) + size_t(tileIndex * tile + x)) * 4;
                    data[dst + 0] = image[src + 0];
                    data[dst + 1] = image[src + 1];
                    data[dst + 2] = image[src + 2];
                    data[dst + 3] = image[src + 3];
                }
            }
            stbi_image_free(image);
            polishCelestialTile(data, tileIndex);
        }
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, tile * tiles, tile, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        return true;
    }

    void polishCelestialTile(std::vector<unsigned char>& data, int tileIndex) {
        const int atlasW = tile * tiles;
        auto pixel = [&](int x, int y) {
            return (size_t(y) * size_t(atlasW) + size_t(tileIndex * tile + x)) * 4;
        };
        auto luminance = [&](size_t i) {
            return 0.2126f * data[i + 0] + 0.7152f * data[i + 1] + 0.0722f * data[i + 2];
        };
        auto hasTransparentNeighbor = [&](int x, int y) {
            for (int oy = -1; oy <= 1; ++oy) {
                for (int ox = -1; ox <= 1; ++ox) {
                    int nx = x + ox, ny = y + oy;
                    if (nx < 0 || nx >= tile || ny < 0 || ny >= tile) return true;
                    if (data[pixel(nx, ny) + 3] < 24) return true;
                }
            }
            return false;
        };

        for (int y = 0; y < tile; ++y) {
            for (int x = 0; x < tile; ++x) {
                size_t i = pixel(x, y);
                if (data[i + 3] < 8) continue;
                float lum = luminance(i);
                bool nearOuterEdge = x < 2 || y < 2 || x >= tile - 2 || y >= tile - 2;

                if (tileIndex == 0) {
                    // Faithful's sun can carry a heavy dark border. Keep the
                    // Minecraft-like square, but warm/brighten dark pixels.
                    if (nearOuterEdge && lum < 45.0f) data[i + 3] = 0;
                    else {
                        float k = lum < 95.0f ? 0.75f : 0.35f;
                        data[i + 0] = (unsigned char)std::clamp(float(data[i + 0]) * (1.0f - k) + 255.0f * k, 0.0f, 255.0f);
                        data[i + 1] = (unsigned char)std::clamp(float(data[i + 1]) * (1.0f - k) + 218.0f * k, 0.0f, 255.0f);
                        data[i + 2] = (unsigned char)std::clamp(float(data[i + 2]) * (1.0f - k) + 74.0f * k, 0.0f, 255.0f);
                        data[i + 3] = std::max<unsigned char>(data[i + 3], 235);
                    }
                } else {
                    // Remove only outline-like dark pixels so the eight moon
                    // phase interiors still read correctly.
                    if (lum < 36.0f && (nearOuterEdge || hasTransparentNeighbor(x, y))) data[i + 3] = 0;
                }
            }
        }
    }

    Vec3 arcDirection(float phase) const {
        phase = std::clamp(phase, 0.0f, 1.0f);
        float angle = phase * 3.14159265f;

        // East-to-west sky arc: x=-1 at sunrise, x=+1 at sunset, y highest at noon.
        // A slight z offset keeps the body readable without making it feel glued to the HUD.
        return normalize({-std::cos(angle), std::sin(angle), 0.18f});
    }

    void drawBody(int tileIndex, Vec3 camera, Vec3 direction, float size, float alpha) {
        glUniform1f(glGetUniformLocation(program, "uAlpha"), std::clamp(alpha, 0.0f, 1.0f));
        Vec3 center = camera + direction * skyDistance;
        Vec3 toCamera = normalize(camera - center);
        Vec3 right = normalize(cross({0.0f, 1.0f, 0.0f}, toCamera));
        if (dot(right, right) < 0.001f) right = {1.0f, 0.0f, 0.0f};
        Vec3 up = normalize(cross(toCamera, right));

        Vec3 p0 = center - right * size - up * size;
        Vec3 p1 = center + right * size - up * size;
        Vec3 p2 = center + right * size + up * size;
        Vec3 p3 = center - right * size + up * size;
        float u0 = float(tileIndex) / float(tiles), u1 = float(tileIndex + 1) / float(tiles);
        float verts[] = {
            p0.x, p0.y, p0.z, u0, 1.0f, p1.x, p1.y, p1.z, u1, 1.0f, p2.x, p2.y, p2.z, u1, 0.0f,
            p0.x, p0.y, p0.z, u0, 1.0f, p2.x, p2.y, p2.z, u1, 0.0f, p3.x, p3.y, p3.z, u0, 0.0f
        };
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
};
