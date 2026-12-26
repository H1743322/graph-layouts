#include "input.hpp"
#include "camera.hpp"
#include <GLFW/glfw3.h>
#include <cmath>
#include <utility>

void CameraInput::update(Camera2D& camera, GLFWwindow* window, float deltaTime,
                         bool captureKeyboard, bool captureMouse) {
    if (!captureKeyboard) {
        handleKeyboard(camera, window, deltaTime);
    }

    const double scrollY = std::exchange(scrollY_, 0.0);
    if (captureMouse || !glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
        dragging_ = false;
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
    const float panStep = 500.0f * deltaTime;
    const double zoomSpeed = 4.0;

    float dx = 0.0f;
    float dy = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        dy += panStep;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        dy -= panStep;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        dx -= panStep;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        dx += panStep;
    if (dx != 0.0f || dy != 0.0f)
        camera.panBy(dx, dy);

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        camera.zoomBy(std::pow(zoomSpeed, deltaTime));
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        camera.zoomBy(std::pow(zoomSpeed, -deltaTime));
}

void CameraInput::handleDrag(Camera2D& camera, GLFWwindow* window) {
    const bool rightPressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    const bool leftPressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    if (!leftPressed && !rightPressed) {
        dragging_ = false;
        return;
    }

    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (dragging_) {
        const bool controlHeld = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
                                 glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS;
        if (controlHeld) {
            constexpr double radiansPerPixel = 0.01;
            camera.rotateBy(static_cast<float>((x - lastCursorX_) * radiansPerPixel));
        } else {
            camera.panBy(lastCursorX_ - x, y - lastCursorY_);
        }
    }
    lastCursorX_ = x;
    lastCursorY_ = y;
    dragging_ = true;
}

void CameraInput::scrollCallback(GLFWwindow* window, double, double yOffset) {
    if (auto* input = static_cast<CameraInput*>(glfwGetWindowUserPointer(window))) {
        input->scrollY_ += yOffset;
    }
}
