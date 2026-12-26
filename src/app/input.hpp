#pragma once

struct Camera2D;
struct GLFWwindow;

class CameraInput {
  public:
    void update(Camera2D& camera, GLFWwindow* window, float deltaTime, bool captureKeyboard,
                bool captureMouse);
    static void scrollCallback(GLFWwindow* window, double xOffset, double yOffset);

  private:
    void handleKeyboard(Camera2D& camera, GLFWwindow* window, float deltaTime);
    void handleDrag(Camera2D& camera, GLFWwindow* window, bool captureKeyboard);

    bool dragging_ = false;
    double lastCursorX_ = 0.0;
    double lastCursorY_ = 0.0;
    double scrollY_ = 0.0;
};
