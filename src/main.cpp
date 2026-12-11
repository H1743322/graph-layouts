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
#include <expected>
#include <print>
#include <string>
#include <utility>

constexpr int WIDTH = 1440;
constexpr int HEIGHT = 900;

static std::expected<void, std::string>
handleUiAction(UiAction action, const UIManager& ui, Graph& graph, Render& render,
               int windowWidth, int windowHeight) {
    switch (action) {
    case UiAction::None:
        return {};
    case UiAction::SetVSync:
        glfwSwapInterval(ui.vsyncEnabled() ? 1 : 0);
        return {};
    case UiAction::LoadGraph: {
        auto loaded = loadGraph(ui.graphLoadSettings(), graph.directed, windowWidth, windowHeight);
        if (!loaded) {
            return std::unexpected(std::move(loaded.error()));
        }
        if (const auto uploaded = render.uploadGraph(*loaded); !uploaded) {
            return std::unexpected(uploaded.error());
        }
        graph = std::move(*loaded);
        return {};
    }
    case UiAction::ApplyLayout: {
        auto previousNodes = graph.nodes;
        if (auto result = applyLayout(graph, ui.layoutSettings()); !result) {
            return result;
        }
        if (const auto uploaded = render.uploadPositions(graph); !uploaded) {
            graph.nodes.swap(previousNodes);
            return std::unexpected(uploaded.error());
        }
        return {};
    }
    }
    return std::unexpected("Unknown UI action.");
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

    Graph graph;
    std::size_t edgeCount = 0;
    Camera2D camera;
    int windowWidth, windowHeight;
    glfwGetWindowSize(window, &windowWidth, &windowHeight);
    UIManager ui(windowWidth, windowHeight);
    std::string actionError;
    double lastTime = glfwGetTime();

    {
        Render render;
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            const double currentTime = glfwGetTime();
            const auto deltaTime = static_cast<float>(currentTime - lastTime);
            lastTime = currentTime;

            // Input
            const auto& io = ImGui::GetIO();
            input.update(camera, window, deltaTime, io.WantCaptureKeyboard, io.WantCaptureMouse);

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

            // Render UI
            const auto action = ui.render(graph.nodes.size(), edgeCount, actionError);
            if (action != UiAction::None) {
                auto result = handleUiAction(action, ui, graph, render, windowWidth, windowHeight);
                if (result) {
                    if (action == UiAction::LoadGraph) {
                        edgeCount = graph.getEdgeCount();
                    }
                    actionError.clear();
                } else {
                    actionError = std::move(result.error());
                }
            }
            ImGui::Render();

            // Render scene
            render.setViewport(windowWidth, windowHeight, framebufferWidth, framebufferHeight);
            glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            // Render graph
            render.renderGraph(camera, ui.renderOptions());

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
