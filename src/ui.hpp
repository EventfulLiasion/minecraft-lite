#pragma once

static double lastX = 640, lastY = 360;
static float yaw = -45.0f, pitch = -18.0f;
static bool firstMouse = true;

static void mouseCallback(GLFWwindow*, double xpos, double ypos) {
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float dx = float(xpos - lastX), dy = float(lastY - ypos);
    lastX = xpos; lastY = ypos;
    yaw += dx * 0.08f;
    pitch = std::clamp(pitch + dy * 0.08f, -89.0f, 89.0f);
}

static Vec3 frontDir() {
    float cy = std::cos(yaw * 0.0174533f), sy = std::sin(yaw * 0.0174533f);
    float cp = std::cos(pitch * 0.0174533f), sp = std::sin(pitch * 0.0174533f);
    return normalize({cy * cp, sp, sy * cp});
}

static void addRect(std::vector<float>& ui, float x0, float y0, float x1, float y1, Vec3 c) {
    float v[] = {x0,y0,c.x,c.y,c.z, x1,y0,c.x,c.y,c.z, x1,y1,c.x,c.y,c.z,
                 x0,y0,c.x,c.y,c.z, x1,y1,c.x,c.y,c.z, x0,y1,c.x,c.y,c.z};
    ui.insert(ui.end(), std::begin(v), std::end(v));
}

static void addIcon(std::vector<float>& ui, float x0, float y0, float x1, float y1, TextureId texture, const std::array<float, 4>& tint) {
    UvRect uv = gAtlas.uv[size_t(texture)];
    float v[] = {
        x0,y0,uv.u0,uv.v1,tint[0],tint[1],tint[2],tint[3],
        x1,y0,uv.u1,uv.v1,tint[0],tint[1],tint[2],tint[3],
        x1,y1,uv.u1,uv.v0,tint[0],tint[1],tint[2],tint[3],
        x0,y0,uv.u0,uv.v1,tint[0],tint[1],tint[2],tint[3],
        x1,y1,uv.u1,uv.v0,tint[0],tint[1],tint[2],tint[3],
        x0,y1,uv.u0,uv.v0,tint[0],tint[1],tint[2],tint[3]
    };
    ui.insert(ui.end(), std::begin(v), std::end(v));
}

static void drawUI(GLuint program, GLuint textureProgram, GLuint vao, GLuint vbo, GLuint iconVao, GLuint iconVbo, int selectedSlot, bool inventoryOpen, const std::array<InventoryIcon, 27>& mainInventory, const HeldItem& heldItem) {
    std::vector<float> ui;
    std::vector<float> icons;
    float s = 0.018f;
    addRect(ui, -s, -0.0025f, s, 0.0025f, {1,1,1});
    addRect(ui, -0.0025f, -s, 0.0025f, s, {1,1,1});
    float cell = 0.075f, y0 = -0.91f, gap = 0.006f, start = -4.5f * cell;
    for (int i = 0; i < int(HOTBAR.size()); ++i) {
        float x0 = start + i * (cell + gap), x1 = x0 + cell;
        Vec3 c = i == selectedSlot ? Vec3{0.95f,0.95f,0.95f} : Vec3{0.23f,0.23f,0.23f};
        addRect(ui, x0, y0, x1, y0 + cell, c);
        addRect(ui, x0 + 0.006f, y0 + 0.006f, x1 - 0.006f, y0 + cell - 0.006f, {0.12f, 0.12f, 0.12f});
        addIcon(icons, x0 + 0.012f, y0 + 0.012f, x1 - 0.012f, y0 + cell - 0.012f, iconTextureFor(HOTBAR[i]), tintFor(HOTBAR[i], 2));
    }
    if (inventoryOpen) {
        float invCell = 0.082f;
        float invGap = 0.008f;
        float invStartX = -4.5f * invCell;
        float invStartY = -0.12f;
        addRect(ui, -0.46f, -0.42f, 0.46f, 0.20f, {0.10f, 0.10f, 0.10f});
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 9; ++col) {
                float x0 = invStartX + col * (invCell + invGap);
                float yy0 = invStartY + row * (invCell + invGap);
                int slot = row * 9 + col;
                Vec3 slotBorder = slot == heldItem.inventorySlot ? Vec3{0.95f, 0.95f, 0.95f} : Vec3{0.30f, 0.30f, 0.30f};
                addRect(ui, x0, yy0, x0 + invCell, yy0 + invCell, slotBorder);
                addRect(ui, x0 + 0.010f, yy0 + 0.010f, x0 + invCell - 0.010f, yy0 + invCell - 0.010f, {0.16f, 0.16f, 0.16f});
                const InventoryIcon& icon = mainInventory[size_t(slot)];
                if (icon.filled) addIcon(icons, x0 + 0.016f, yy0 + 0.016f, x0 + invCell - 0.016f, yy0 + invCell - 0.016f, icon.texture, icon.tint);
            }
        }
    }
    if (heldItem.icon.filled) {
        addIcon(icons, 0.58f, -0.86f, 0.88f, -0.50f, heldItem.icon.texture, heldItem.icon.tint);
    }
    glUseProgram(program);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(ui.size() * sizeof(float)), ui.data(), GL_DYNAMIC_DRAW);
    glDisable(GL_DEPTH_TEST);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(ui.size() / 5));
    if (!icons.empty()) {
        glUseProgram(textureProgram);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, gAtlas.id);
        glUniform1i(glGetUniformLocation(textureProgram, "uAtlas"), 0);
        glBindVertexArray(iconVao);
        glBindBuffer(GL_ARRAY_BUFFER, iconVbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(icons.size() * sizeof(float)), icons.data(), GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, GLsizei(icons.size() / 8));
    }
    glEnable(GL_DEPTH_TEST);
}
