#include "Input.h"
#include <iostream>

static bool down(GLFWwindow* w, int key) { return glfwGetKey(w, key) == GLFW_PRESS; }

// 1 se só a primeira tecla está premida, -1 se só a segunda
static float axis(GLFWwindow* w, int positive, int negative) {
    return float(down(w, positive)) - float(down(w, negative));
}

// Rato: só na primeira pessoa

static void mouseLook(GLFWwindow* window, Camera& camera) {
    static bool active = false;
    static double lastX = 0.0, lastY = 0.0;
    bool first = camera.mode == CameraMode::FirstPerson;
    double x, y;

    if (first != active) { // mudou de câmara: prender ou soltar o rato
        glfwSetInputMode(window, GLFW_CURSOR, first ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        glfwGetCursorPos(window, &lastX, &lastY);
        camera.look = glm::vec2(0.0f);
        active = first;
    }
    if (!first) return;

    // O movimento desde a última imagem roda a cabeça (0.00008 = sensibilidade)
    glfwGetCursorPos(window, &x, &y);
    camera.lookAround(float(x - lastX) * 0.00008f, float(lastY - y) * 0.00008f);
    lastX = x;
    lastY = y;
}

// Teclado

BikeInput processInput(GLFWwindow* window, Camera& camera, float deltaTime) {
    if (down(window, GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(window, true);

    static bool cWasDown = false, spaceWasDown = false;
    bool c = down(window, GLFW_KEY_C), space = down(window, GLFW_KEY_SPACE);
    if (c && !cWasDown) camera.nextMode();

    // Câmara livre: setas (a Camera ignora-as nos outros modos)
    camera.move(axis(window, GLFW_KEY_UP, GLFW_KEY_DOWN), 800.0f * deltaTime);
    camera.turn(axis(window, GLFW_KEY_RIGHT, GLFW_KEY_LEFT) * 1.2f * deltaTime);
    // Zoom: 0.2 é a rapidez; 0.40 é o máximo de aproximação e 0.70 o de afastamento
    camera.zoom = glm::clamp(camera.zoom + axis(window, GLFW_KEY_Z, GLFW_KEY_X) * 0.2f * deltaTime, 0.40f, 0.70f);
    mouseLook(window, camera);

    // Bicicleta: só na primeira e na terceira pessoa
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
				 "F        dia\n"
				 "G        por do sol\n"
				 "H dia    noite\n"
				 "J        nascer do sol\n"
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