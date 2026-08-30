#include "platform.hpp"
#include "math.hpp"
#include "blocks.hpp"
#include "assets.hpp"
#include "chunk.hpp"
#include "terrain.hpp"
#include "world.hpp"
#include "items.hpp"
#include "rendering.hpp"
#include "ui.hpp"
#include "sky_time.hpp"

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Minecraft Lite - procedural voxel hills", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSwapInterval(1);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return 1;
    glEnable(GL_FRAMEBUFFER_SRGB);

    GLuint uiProgram = makeProgram(flatVS, colorFS);
    GLuint uiTextureProgram = makeProgram(uiTextureVS, uiTextureFS);
    GLuint uiVao, uiVbo;
    GLuint uiIconVao, uiIconVbo;

    glGenVertexArrays(1, &uiVao);
    glGenBuffers(1, &uiVbo);
    glBindVertexArray(uiVao);
    glBindBuffer(GL_ARRAY_BUFFER, uiVbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);

    glGenVertexArrays(1, &uiIconVao);
    glGenBuffers(1, &uiIconVbo);
    glBindVertexArray(uiIconVao);
    glBindBuffer(GL_ARRAY_BUFFER, uiIconVbo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(2 * sizeof(float)));
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(4 * sizeof(float)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);

    TimeMode selectedTimeMode = chooseTimeMode(window, uiProgram, uiVao, uiVbo);
    if (glfwWindowShouldClose(window)) {
        glfwTerminate();
        return 0;
    }
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    firstMouse = true;

    if (!loadTextureAtlas(gAtlas)) {
        std::cerr << "Could not build texture atlas. Check assets/textures/block/*.png\n";
        return 1;
    }

    GLuint voxelProgram = makeProgram(voxelVS, texturedFS);
    GLuint skyProgram = makeProgram(skyBodyVS, skyBodyFS);
    GLuint skyEffectProgram = makeProgram(skyEffectVS, skyEffectFS);
    SkyBodyRenderer skyBodies;
    skyBodies.create(skyProgram);
    SkyEffectsRenderer skyEffects;
    skyEffects.create(skyEffectProgram);

    World world;
    Vec3 cam{8.0f, 32.0f, 24.0f};
    world.updateAround(cam);
    TimeSystem timeSystem(selectedTimeMode);
    int selectedSlot = 0;
    std::array<int, HOTBAR.size()> inventory = {20, 20, 20, 20, 20, 20, 20, 12, 16};
    std::array<InventoryIcon, 27> mainInventory{};
    mainInventory[0] = {TextureId::IronPickaxe, {1.0f, 1.0f, 1.0f, 1.0f}, true};
    mainInventory[1] = {TextureId::IronAxe, {1.0f, 1.0f, 1.0f, 1.0f}, true};
    mainInventory[2] = {TextureId::IronSword, {1.0f, 1.0f, 1.0f, 1.0f}, true};
    mainInventory[3] = {TextureId::IronShovel, {1.0f, 1.0f, 1.0f, 1.0f}, true};
    HeldItem heldItem{};
    std::array<bool, 4> inventoryKeyWasDown = {false, false, false, false};
    bool leftWasDown = false;
    bool rightWasDown = false;
    bool eWasDown = false;
    bool inventoryOpen = false;
    double nextFluidTick = glfwGetTime() + 0.2;

    double prev = glfwGetTime();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = float(now - prev);
        prev = now;
        timeSystem.update(dt);
        TimeRenderState timeState = timeSystem.renderState();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
        Vec3 f = frontDir();
        Vec3 right = normalize(cross(f, {0, 1, 0}));
        float speed = (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ? 30.0f : 14.0f) * dt;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cam = cam + f * speed;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cam = cam - f * speed;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cam = cam - right * speed;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cam = cam + right * speed;
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) cam.y += speed;
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) cam.y -= speed;
        world.updateAround(cam);

        if (inventoryOpen) {
            for (int i = 0; i < int(inventoryKeyWasDown.size()); ++i) {
                bool keyDown = glfwGetKey(window, GLFW_KEY_1 + i) == GLFW_PRESS;
                if (keyDown && !inventoryKeyWasDown[size_t(i)] && mainInventory[size_t(i)].filled) {
                    heldItem.icon = mainInventory[size_t(i)];
                    heldItem.inventorySlot = i;
                }
                inventoryKeyWasDown[size_t(i)] = keyDown;
            }
        } else {
            inventoryKeyWasDown = {false, false, false, false};
            for (int i = 0; i < int(HOTBAR.size()); ++i) {
                if (glfwGetKey(window, GLFW_KEY_1 + i) == GLFW_PRESS) selectedSlot = i;
            }
        }
        bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
        if (eDown && !eWasDown) inventoryOpen = !inventoryOpen;
        eWasDown = eDown;

        bool leftDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        bool rightDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
        BlockHit hit = world.raycast(cam, f);

        if (leftDown && !leftWasDown && hit.hit) {
            if (world.setBlock(hit.x, hit.y, hit.z, Air)) {
                int slot = slotForBlock(hit.block);
                if (slot >= 0 && !isWater(hit.block)) inventory[slot] = std::min(inventory[slot] + 1, 999);
            }
        }

        if (rightDown && !rightWasDown && hit.hit) {
            Block selectedBlock = HOTBAR[selectedSlot];
            bool canPlace = inventory[selectedSlot] > 0 || selectedBlock == WaterSource;
            bool targetEmpty = world.getBlock(hit.placeX, hit.placeY, hit.placeZ) == Air;
            bool notInsideCamera = int(std::floor(cam.x)) != hit.placeX || int(std::floor(cam.y)) != hit.placeY || int(std::floor(cam.z)) != hit.placeZ;
            if (canPlace && targetEmpty && notInsideCamera && world.setBlock(hit.placeX, hit.placeY, hit.placeZ, selectedBlock)) {
                if (selectedBlock != WaterSource) inventory[selectedSlot] = std::max(0, inventory[selectedSlot] - 1);
            }
        }

        leftWasDown = leftDown;
        rightWasDown = rightDown;

        if (now >= nextFluidTick) {
            world.tickFluids();
            nextFluidTick = now + 0.22;
        }

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        Mat4 proj = perspective(70.0f * 0.0174533f, float(width) / float(std::max(height, 1)), 0.05f, 250.0f);
        Mat4 view = lookAt(cam, cam + f, {0, 1, 0});
        Mat4 mvp = multiply(proj, view);

        bool cameraUnderwater = isWater(world.getBlock(int(std::floor(cam.x)), int(std::floor(cam.y)), int(std::floor(cam.z))));
        Vec3 clearColor = cameraUnderwater ? Vec3{0.05f, 0.26f, 0.46f} : timeState.skyColor;
        Vec3 fogColor = cameraUnderwater ? Vec3{0.06f, 0.30f, 0.58f} : timeState.fogColor;
        float ambient = cameraUnderwater ? timeState.ambient * 0.82f : timeState.ambient;

        glClearColor(clearColor.x, clearColor.y, clearColor.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        skyEffects.drawStars(timeState, cam, mvp);
        skyBodies.draw(timeState, cam, mvp);

        glUseProgram(voxelProgram);
        glUniformMatrix4fv(glGetUniformLocation(voxelProgram, "uMVP"), 1, GL_FALSE, mvp.m);
        glUniform3f(glGetUniformLocation(voxelProgram, "uCameraPos"), cam.x, cam.y, cam.z);
        glUniform1f(glGetUniformLocation(voxelProgram, "uAmbient"), ambient);
        glUniform3f(glGetUniformLocation(voxelProgram, "uFogColor"), fogColor.x, fogColor.y, fogColor.z);
        glUniform1i(glGetUniformLocation(voxelProgram, "uUnderwater"), cameraUnderwater ? 1 : 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, gAtlas.id);
        glUniform1i(glGetUniformLocation(voxelProgram, "uAtlas"), 0);
        world.draw();
        skyEffects.drawClouds(timeState, cam, mvp);

        drawUI(uiProgram, uiTextureProgram, uiVao, uiVbo, uiIconVao, uiIconVbo, selectedSlot, inventoryOpen, mainInventory, heldItem);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    world.destroy();
    skyEffects.destroy();
    skyBodies.destroy();
    gAtlas.destroy();
    glfwTerminate();
    return 0;
}
