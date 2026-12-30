#pragma once
#include <GLFW/glfw3.h>
#include "../camera/Camera.h"

// Reads the keyboard once per frame and updates the camera
void processInput(GLFWwindow* window, Camera& camera, float deltaTime);
