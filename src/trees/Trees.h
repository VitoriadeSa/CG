#pragma once
#include <GL/glew.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#undef TINYOBJLOADER_IMPLEMENTATION 
#include <tiny_obj_loader.h>
#include <stb/stb_image.h>
#include "../render/Shader.h"
#include "../terrain/Skybox.h"  // hashValue
#include "../terrain/Terrain.h"

// Árvores: posições no terreno e desenho só do que se vê 

// Malha com 8 números por vértice: posição, normal e coordenada de textura
inline GLuint makeMesh(const std::vector<float>& data) {
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    const int sizes[3] = {3, 3, 2}, starts[3] = {0, 3, 6};
    for (int a = 0; a < 3; ++a) {
        glVertexAttribPointer(a, sizes[a], GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                              reinterpret_cast<void*>(starts[a] * sizeof(float)));
        glEnableVertexAttribArray(a);
    }
    return vao;
}

inline GLuint makeBuffer(GLenum target, size_t bytes, const void* data) {
    GLuint id;
    glGenBuffers(1, &id);
    glBindBuffer(target, id);
    glBufferData(target, bytes, data, GL_DYNAMIC_DRAW);
    return id;
}

struct Trees {
    GLuint mesh[2], visible[2], all = 0, commands = 0, texture = 0, cull = 0, program = 0;
    GLuint count[2]; // vértices da árvore completa e da árvore distante
    GLuint total = 0;

    bool load(const Terrain& terrain, const std::vector<glm::vec3>& path) {
        cull = linkProgram({compileShader(GL_COMPUTE_SHADER, "shaders/tree_cull.comp")});
        program = makeProgram("shaders/tree.vert", "shaders/tree.frag");
        if (!cull || !program) return false;

        // Modelo completo (.obj) 
        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;
        std::string warn, err;
        if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err,
                              "data/models/pine_tree.obj", "data/models")) {
            std::cerr << "Erro no pine_tree.obj " << err << "\n";
            return false;
        }
        std::vector<float> data;
        for (const auto& shape : shapes)
            for (const auto& i : shape.mesh.indices) {
                for (int k = 0; k < 3; ++k) data.push_back(attrib.vertices[3 * i.vertex_index + k]);
                for (int k = 0; k < 3; ++k) data.push_back(attrib.normals[3 * i.normal_index + k]);
                data.push_back(attrib.texcoords[2 * i.texcoord_index]);
                data.push_back(1.0f - attrib.texcoords[2 * i.texcoord_index + 1]);
            }
        mesh[0] = makeMesh(data);
        count[0] = static_cast<GLuint>(data.size() / 8);

        // Árvore distante: dois triângulos cruzados 
        std::vector<float> far = {
            -3, 2, 0,  0, 1, 0,  0, 0,   3, 2, 0,  0, 1, 0,  0, 0,   0, 12, 0,  0, 1, 0,  0, 0,
             0, 2, -3, 0, 1, 0,  0, 0,   0, 2, 3,  0, 1, 0,  0, 0,   0, 12, 0,  0, 1, 0,  0, 0};
        mesh[1] = makeMesh(far);
        count[1] = 6;

        // Posições: grelha de 18 m com um desvio aleatório 
        std::vector<glm::vec4> trees; // xyz = posição, w = escala
        const float step = 18.0f;
        int columns = int(terrain.sizeX() / step), rows = int(terrain.sizeZ() / step);
        for (int j = 0; j < rows; ++j)
            for (int i = 0; i < columns; ++i) {
                // Manchas de floresta, com clareiras entre elas
                if (hashValue(i / 8, j / 8) < 0.45f) continue;
                float x = (i + hashValue(i, j)) * step - terrain.sizeX() / 2;
                float z = (j + hashValue(i + 911, j)) * step - terrain.sizeZ() / 2;
                float y = terrain.height(x, z);

                // Sem árvores no alto (rocha) nem em encostas íngremes
                if (y > terrain.minHeight() + 0.7f * (terrain.maxHeight() - terrain.minHeight())) continue;
                if (glm::abs(terrain.height(x + 5, z) - terrain.height(x - 5, z)) > 6.0f ||
                    glm::abs(terrain.height(x, z + 5) - terrain.height(x, z - 5)) > 6.0f) continue;

                // Nem a menos de 12 m da trilha
                bool onTrail = false;
                for (const glm::vec3& p : path)
                    if (glm::distance(glm::vec2(x, z), glm::vec2(p.x, p.z)) < 12.0f) { onTrail = true; break; }
                if (onTrail) continue;

                trees.emplace_back(x, y - 0.2f, z, 0.6f + 0.5f * hashValue(i, j + 577));
            }
        total = static_cast<GLuint>(trees.size());
        std::cout << "Arvores: " << total << "\n";

        all = makeBuffer(GL_SHADER_STORAGE_BUFFER, trees.size() * sizeof(glm::vec4), trees.data());
        for (int k = 0; k < 2; ++k)
            visible[k] = makeBuffer(GL_SHADER_STORAGE_BUFFER, total * sizeof(GLuint), nullptr);
        commands = makeBuffer(GL_DRAW_INDIRECT_BUFFER, 8 * sizeof(GLuint), nullptr);

        // Textura (o fundo transparente é recortado no shader)
        int w, h, channels;
        unsigned char* pixels = stbi_load("data/models/pine_tree.png", &w, &h, &channels, 4);
        if (!pixels) { std::cerr << "Erro no pine_tree.png\n"; return false; }
        glActiveTexture(GL_TEXTURE7);
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        stbi_image_free(pixels);
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "uTex"), 7);
        return true;
    }

    void render(const glm::mat4& viewProj, const glm::vec3& eye, float zoom) const {
        // O compute shader separa as árvores visíveis (próximas e distantes)
        const GLuint start[8] = {count[0], 0, 0, 0, count[1], 0, 0, 0};
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, commands);
        glBufferSubData(GL_DRAW_INDIRECT_BUFFER, 0, sizeof(start), start);

        glUseProgram(cull);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, all);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, visible[0]);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, visible[1]);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, commands);
        glUniformMatrix4fv(glGetUniformLocation(cull, "uViewProj"), 1, GL_FALSE, glm::value_ptr(viewProj));
        glUniform3fv(glGetUniformLocation(cull, "uEye"), 1, glm::value_ptr(eye));
        // Com zoom in (zoom menor), o modelo completo vai mais longe
        glUniform1f(glGetUniformLocation(cull, "uNearDistance"), 250.0f * 0.577f / zoom);
        glDispatchCompute((total + 63) / 64, 1, 1);
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_COMMAND_BARRIER_BIT);

        // Desenhar cada grupo; o número de árvores vem do compute shader
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program, "uViewProj"), 1, GL_FALSE, glm::value_ptr(viewProj));
        for (int k = 0; k < 2; ++k) {
            glUniform1i(glGetUniformLocation(program, "uFar"), k);
            glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, visible[k]);
            glBindVertexArray(mesh[k]);
            glDrawArraysIndirect(GL_TRIANGLES, reinterpret_cast<void*>(k * 4 * sizeof(GLuint)));
        }
    }
};