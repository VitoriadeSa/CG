#pragma once
#include <GLFW/glfw3.h>
#include "../camera/Camera.h"

// Comandos

struct BikeInput {
    bool start = false; // Espaco acabou de ser premido
    bool brake = false; // S premido
    bool sprint = false; // Shift premido
    float steer = 0.0f; // -1 esquerda (A), 1 direita (D)
};

BikeInput processInput(GLFWwindow* window, Camera& camera, float deltaTime);
void printControls();