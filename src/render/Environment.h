#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <iostream>
#include "../terrain/Skybox.h"

// Ambiente: dia, pôr do sol, noite e nascer do sol 

struct Environment {
    int mode = 0; // 0 dia, 1 pôr do sol, 2 noite, 3 nascer do sol

    // Um cubemap por ambiente, nas unidades 5, 8, 9 e 10
    void init() {
        for (int m = 0; m < 4; ++m) {
            glActiveTexture(GL_TEXTURE0 + unit(m));
            makeSkyCube(m);
        }
    }

    static int unit(int m) { return m == 0 ? 5 : 7 + m; }

    void readKeys(GLFWwindow* window) {
        if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) mode = 0;
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS) mode = 1;
        if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS) mode = 2;
        if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) mode = 3;
    }

    // Envia as cores da luz e a lanterna para um shader
    void apply(GLuint program, const glm::vec3& lampPos, const glm::vec3& lampDir) const {
        // À noite, a "luz do sol" é o luar: prateado, um pouco azulado
        const glm::vec3 sun[4] = {{1.0f, 0.9f, 0.7f}, {1.1f, 0.5f, 0.22f},
                                  {0.38f, 0.44f, 0.58f}, {1.0f, 0.75f, 0.55f}};
        const glm::vec3 ambient[4] = {{0.35f, 0.4f, 0.5f}, {0.3f, 0.22f, 0.3f},
                                      {0.10f, 0.13f, 0.21f}, {0.32f, 0.3f, 0.4f}};
        glUseProgram(program);
        glUniform3fv(glGetUniformLocation(program, "uSunColor"), 1, &sun[mode].x);
        glUniform3fv(glGetUniformLocation(program, "uAmbient"), 1, &ambient[mode].x);
        glUniform3fv(glGetUniformLocation(program, "uLampPos"), 1, &lampPos.x);
        glUniform3fv(glGetUniformLocation(program, "uLampDir"), 1, &lampDir.x);
        glUniform1i(glGetUniformLocation(program, "uLampOn"), mode == 2);
    }
};