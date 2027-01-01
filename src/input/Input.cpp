#include "Input.h"
#include <iostream>

static bool down(GLFWwindow* w, int key) { return glfwGetKey(w, key) == GLFW_PRESS; }

// 1 se so a primeira tecla esta premida, -1 se so a segunda
static float axis(GLFWwindow* w, int positive, int negative) {
    return float(down(w, positive)) - float(down(w, negative));
}

// Rato: so na primeira pessoa

static void mouseLook(GLFWwindow* window, Camera& camera) {
    static bool active = false;
    static double lastX = 0.0, lastY = 0.0;
    bool first = camera.mode == CameraMode::FirstPerson;
    double x, y;

    if (first != active) { // mudou de camara: prender ou soltar o rato
        glfwSetInputMode(window, GLFW_CURSOR, first ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        glfwGetCursorPos(window, &lastX, &lastY);
        camera.look = glm::vec2(0.0f);
        active = first;
    }
    if (!first) return;

    glfwGetCursorPos(window, &x, &y);
    camera.lookAround(float(x - lastX) * 0.002f, float(lastY - y) * 0.002f);
    lastX = x;
    lastY = y;
}

// Teclado

BikeInput processInput(GLFWwindow* window, Camera& camera, float deltaTime) {
    if (down(window, GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(window, true);

    static bool cWasDown = false, spaceWasDown = false;
    bool c = down(window, GLFW_KEY_C), space = down(window, GLFW_KEY_SPACE);
    if (c && !cWasDown) camera.nextMode();

    // Camara livre: setas (Camera ignora-as nos outros modos)
    camera.move(axis(window, GLFW_KEY_UP, GLFW_KEY_DOWN), 800.0f * deltaTime);
    camera.turn(axis(window, GLFW_KEY_RIGHT, GLFW_KEY_LEFT) * 1.2f * deltaTime);
    camera.zoom = glm::clamp(camera.zoom + axis(window, GLFW_KEY_Z, GLFW_KEY_X) * 0.5f * deltaTime, 0.13f, 0.84f);
    mouseLook(window, camera);

    // Bicicleta: so na primeira e terceira pessoa
    BikeInput bike;
    if (camera.mode != CameraMode::Free) {
        bike.start = space && !spaceWasDown;
        bike.brake = down(window, GLFW_KEY_S);
        bike.sprint = down(window, GLFW_KEY_LEFT_SHIFT);
        bike.steer = axis(window, GLFW_KEY_D, GLFW_KEY_A);
    }
    cWasDown = c;
    spaceWasDown = space;
    return bike;
}

void printControls() {
    std::cout << "\n===== CONTROLOS =====\n"
                 "C        mudar de camara (livre, 1a pessoa, 3a pessoa)\n"
                 "X / Z    aproximar / afastar\n"
                 "Esc      sair\n"
                 "-- Camara 1 (livre) --\n"
                 "Setas    avancar, recuar e rodar\n"
                 "-- Camaras 2 e 3 (bicicleta) --\n"
                 "Espaco   comecar a pedalar\n"
                 "S        travar (manter premido)\n"
                 "Shift    sprint\n"
                 "A / D    virar\n"
                 "-- Camara 2 --\n"
                 "Rato     olhar em volta\n\n";
}