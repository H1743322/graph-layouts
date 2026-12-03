#include <glad/glad.h>

#include "graph.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "input.hpp"
#include "render.hpp"
#include "ui.hpp"
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdio>
#include <print>

constexpr float WIDTH = 1440;
constexpr float HEIGHT = 900;

// void framebuffer_size_callback(GLFWwindow *window, int width, int height) { glViewport(0, 0, width,
// height); }

int main() {

    if (!glfwInit()) {
        std::println(stderr, "[startup] Failed to initialize GLFW");
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Graph Layouts", nullptr, nullptr);
    if (!window) {
        std::println(stderr, "[startup] Failed to create the GLFW window");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::println(stderr, "[startup] Failed to initialize GLAD");
        return -1;
    }

    // ImGui init
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    ImGui::StyleColorsDark();

    Graph graph;
    Camera2D camera;
    Render render(&graph);
    UIManager ui;

    render.setWindowSize(WIDTH, HEIGHT);

    glfwSetWindowUserPointer(window, &camera);
    glfwSetScrollCallback(window, scrollCallback);

    float lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        glfwPollEvents();

        // Input
        handleCameraInput(camera, window, deltaTime);
        handleMouseCamera(camera, window);

        // ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Render scene
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Render UI
        ui.render(graph, WIDTH, HEIGHT);
        ImGui::Render();


        // Render graph
        render.renderGraph(camera, ui.nodeSize, ui.showOrigin, ui.showGrid);

        // Render ImGui
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
