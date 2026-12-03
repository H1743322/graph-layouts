#include "input.hpp"
#include "camera.hpp"
#include <GLFW/glfw3.h>
#include <cmath>
#include <utility>

void CameraInput::update(Camera2D& camera, GLFWwindow* window, float deltaTime, bool captureKeyboard, bool captureMouse) {
    if (!captureKeyboard) {
        handleKeyboard(camera, window, deltaTime);
    }

    const double scrollY = std::exchange(scrollY_, 0.0);
    if (captureMouse || !glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
        rightDragging_ = false;
        return;
    }

    handleDrag(camera, window);
    if (scrollY > 0.0) {
        camera.zoomBy(std::pow(1.05, scrollY));
    } else if (scrollY < 0.0) {
        camera.zoomBy(std::pow(0.95, -scrollY));
    }
}

void CameraInput::handleKeyboard(Camera2D& camera, GLFWwindow* window, float deltaTime) {
    const float panStep = 500.0f * deltaTime / camera.zoom();
    const double zoomSpeed = 4.0;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.moveBy(0, panStep);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.moveBy(0, -panStep);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.moveBy(-panStep, 0);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.moveBy(panStep, 0);

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        camera.zoomBy(std::pow(zoomSpeed, deltaTime));
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        camera.zoomBy(std::pow(zoomSpeed, -deltaTime));
}

void CameraInput::handleDrag(Camera2D& camera, GLFWwindow* window) {
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) != GLFW_PRESS) {
        rightDragging_ = false;
        return;
    }

    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (rightDragging_) {
        camera.moveBy(-(x - lastCursorX_) / camera.zoom(), (y - lastCursorY_) / camera.zoom());
    }
    lastCursorX_ = x;
    lastCursorY_ = y;
    rightDragging_ = true;
}

void CameraInput::scrollCallback(GLFWwindow* window, double, double yOffset) {
    if (auto* input = static_cast<CameraInput*>(glfwGetWindowUserPointer(window))) {
        input->scrollY_ += yOffset;
    }
}
