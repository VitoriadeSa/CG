#include "Input.h"

// 1 if only the first key is down, -1 if only the second, 0 otherwise
static float axis(GLFWwindow* w, int positive, int negative) {
    return float(glfwGetKey(w, positive) == GLFW_PRESS) -
           float(glfwGetKey(w, negative) == GLFW_PRESS);
}

void processInput(GLFWwindow* window, Camera& camera, float deltaTime) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    camera.move(axis(window, GLFW_KEY_W, GLFW_KEY_S),
                axis(window, GLFW_KEY_D, GLFW_KEY_A),
                axis(window, GLFW_KEY_E, GLFW_KEY_Q),
                (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ? 2500.0f : 800.0f) * deltaTime);

    camera.turn(axis(window, GLFW_KEY_RIGHT, GLFW_KEY_LEFT) * 70.0f * deltaTime,
                axis(window, GLFW_KEY_UP, GLFW_KEY_DOWN) * 70.0f * deltaTime);

    // X zooms in (smaller angle), Z zooms out
    camera.fov = glm::clamp(camera.fov + axis(window, GLFW_KEY_Z, GLFW_KEY_X) * 40.0f * deltaTime, 15.0f, 80.0f);

    // Switch mode once per key press, not once per frame
    static bool wasDown = false;
    bool isDown = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;
    if (isDown && !wasDown) camera.nextMode();
    wasDown = isDown;
}