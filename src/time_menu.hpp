#pragma once

static void drawTimeMenu(GLuint program, GLuint vao, GLuint vbo, int selected) {
    std::vector<float> ui;
    addRect(ui, -1.0f, -1.0f, 1.0f, 1.0f, {0.035f, 0.045f, 0.075f});
    const Vec3 colors[3] = {{0.22f, 0.42f, 0.95f}, {0.95f, 0.78f, 0.25f}, {0.10f, 0.12f, 0.26f}};
    for (int i = 0; i < 3; ++i) {
        float y0 = 0.38f - i * 0.38f;
        Vec3 border = i == selected ? Vec3{1.0f, 1.0f, 1.0f} : Vec3{0.20f, 0.20f, 0.24f};
        addRect(ui, -0.50f, y0 - 0.12f, 0.50f, y0 + 0.12f, border);
        addRect(ui, -0.46f, y0 - 0.08f, 0.46f, y0 + 0.08f, colors[i]);
    }
    glUseProgram(program);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(ui.size() * sizeof(float)), ui.data(), GL_DYNAMIC_DRAW);
    glDisable(GL_DEPTH_TEST);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(ui.size() / 5));
    glEnable(GL_DEPTH_TEST);
}

static TimeMode chooseTimeMode(GLFWwindow* window, GLuint uiProgram, GLuint uiVao, GLuint uiVbo) {
    glfwSetWindowTitle(window, "Choose Time Mode: 1 Dynamic | 2 Permanent Day | 3 Permanent Night | Enter confirms");
    int selected = 0;
    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) selected = 0;
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) selected = 1;
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) selected = 2;
        if (glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_KP_ENTER) == GLFW_PRESS) break;
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) break;

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.035f, 0.045f, 0.075f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawTimeMenu(uiProgram, uiVao, uiVbo, selected);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwSetWindowTitle(window, "Minecraft Lite - procedural voxel hills");
    if (selected == 1) return TimeMode::PermanentDay;
    if (selected == 2) return TimeMode::PermanentNight;
    return TimeMode::Dynamic;
}
