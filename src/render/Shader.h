#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Shaders: ler, compilar e ligar 

inline GLuint compileShader(GLenum type, const char* path) {
    std::ifstream file(path);
    if (!file) std::cerr << "Nao foi possivel abrir " << path << "\n";
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string code = buffer.str();
    const char* src = code.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << path << ":\n" << log << "\n";
    }
    return shader;
}

inline GLuint linkProgram(const std::vector<GLuint>& shaders) {
    GLuint program = glCreateProgram();
    for (GLuint shader : shaders) glAttachShader(program, shader);
    glLinkProgram(program);
    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    return linked ? program : 0;
}

inline GLuint makeProgram(const char* vert, const char* frag) {
    return linkProgram({compileShader(GL_VERTEX_SHADER, vert), compileShader(GL_FRAGMENT_SHADER, frag)});
}

// Geometria: envia uma lista de pontos para a placa grafica

inline GLuint makeVAO(const std::vector<glm::vec3>& vertices) {
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    glEnableVertexAttribArray(0);
    return vao;
}