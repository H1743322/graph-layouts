#include <glad/glad.h>

#include "camera.hpp"
#include "graph_actions.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "input.hpp"
#include "render.hpp"
#include "ui.hpp"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <print>
#include <string>
#include <utility>

constexpr int WIDTH = 1440;
constexpr int HEIGHT = 900;

struct AppState {
    Graph graph;
    Camera2D camera;
    std::size_t edgeCount = 0;
    std::string actionError;
};

static void handleUiAction(UiAction action, const UIManager& ui, AppState& app, Render& render,
                           int windowWidth, int windowHeight) {
    switch (action) {
    case UiAction::None:
        return;
    case UiAction::SetVSync:
        glfwSwapInterval(ui.vsyncEnabled() ? 1 : 0);
        break;
    case UiAction::ResetView:
        app.camera = Camera2D{};
        return;
    case UiAction::LoadGraph: {
        auto loaded =
            loadGraph(ui.graphLoadSettings(), app.graph.directed, windowWidth, windowHeight);
        if (!loaded) {
            app.actionError = std::move(loaded.error());
            return;
        }
        if (const auto uploaded = render.uploadGraph(*loaded); !uploaded) {
            app.actionError = uploaded.error();
            return;
        }
        app.edgeCount = loaded->getEdgeCount();
        app.graph = std::move(*loaded);
        break;
    }
    case UiAction::ApplyLayout: {
        auto previousNodes = app.graph.nodes;
        if (auto result = applyLayout(app.graph, ui.layoutSettings()); !result) {
            app.actionError = std::move(result.error());
            return;
        }
        if (const auto uploaded = render.uploadPositions(app.graph); !uploaded) {
            app.graph.nodes.swap(previousNodes);
            app.actionError = uploaded.error();
            return;
        }
        break;
    }
    }
    app.actionError.clear();
}

static bool initImGui(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        std::println(stderr, "[startup] Failed to initialize the ImGui GLFW backend");
        ImGui::DestroyContext();
        return false;
    }

    if (!ImGui_ImplOpenGL3_Init("#version 330")) {
        std::println(stderr, "[startup] Failed to initialize the ImGui OpenGL backend");
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        return false;
    }

    ImGui::StyleColorsDark();
    return true;
}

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
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    CameraInput input;
    glfwSetWindowUserPointer(window, &input);

    glfwSetScrollCallback(window, CameraInput::scrollCallback);

    // ImGui init
    if (!initImGui(window)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    AppState app;
    int windowWidth, windowHeight;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    UIManager ui(windowWidth, windowHeight);
    double lastTime = glfwGetTime();

    {
        Render render;
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            const double currentTime = glfwGetTime();
            const auto deltaTime = static_cast<float>(currentTime - lastTime);
            lastTime = currentTime;

            int framebufferWidth, framebufferHeight;
            glfwGetWindowSize(window, &windowWidth, &windowHeight);
            glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
            if (windowWidth <= 0 || windowHeight <= 0 || framebufferWidth <= 0 ||
                framebufferHeight <= 0) {
                glfwWaitEventsTimeout(0.05);
                continue;
            }

            // ImGui frame
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            const auto& io = ImGui::GetIO();
            input.update(app.camera, window, deltaTime, io.WantCaptureKeyboard,
                         io.WantCaptureMouse);

            const auto action = ui.render(app.graph.nodes.size(), app.edgeCount, app.actionError);
            handleUiAction(action, ui, app, render, windowWidth, windowHeight);
            ImGui::Render();

            // Render scene
            render.setViewport(windowWidth, windowHeight, framebufferWidth, framebufferHeight);
            glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            // Render graph
            render.renderGraph(app.camera, ui.renderOptions());

            // Render ImGui
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(window);
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
