#pragma once
#include <GL/glew.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <random>
#include <vector>
#undef TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include <stb/stb_image.h>
#include "../render/Shader.h"
#include "../terrain/Skybox.h"  // hashValue
#include "../terrain/Terrain.h"

// Árvores: geradas só à volta da câmara 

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

    const Terrain* ground = nullptr;
    std::vector<glm::vec3> trail;
    int seed = 0; // muda a floresta em cada execução
    glm::vec2 centre{1e9f, 1e9f}; // onde foi a última geração
    float radius = 0.0f;

    bool load(const Terrain& terrain, const std::vector<glm::vec3>& path) {
        ground = &terrain;
        trail = path;
        seed = static_cast<int>(std::random_device{}() % 100000);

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
            -4.5f, 1, 0,  0, 1, 0,  0, 0,   4.5f, 1, 0,  0, 1, 0,  0, 0,   0, 12, 0,  0, 1, 0,  0, 0,
             0, 1, -4.5f, 0, 1, 0,  0, 0,   0, 1, 4.5f,  0, 1, 0,  0, 0,   0, 12, 0,  0, 1, 0,  0, 0};
        mesh[1] = makeMesh(far);
        count[1] = 6;

        // Listas na placa gráfica (o máximo cabe com folga em 40000)
        all = makeBuffer(GL_SHADER_STORAGE_BUFFER, sizeof(glm::vec4), nullptr);
        for (int k = 0; k < 2; ++k)
            visible[k] = makeBuffer(GL_SHADER_STORAGE_BUFFER, 40000 * sizeof(GLuint), nullptr);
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

    // Cria as árvores dentro do raio, à volta de "eye"
    void generate(const glm::vec2& eye, float r) {
        // Só os pontos da trilha que estão perto interessam
        std::vector<glm::vec2> close;
        for (const glm::vec3& p : trail)
            if (glm::distance(eye, glm::vec2(p.x, p.z)) < r + 50.0f) close.emplace_back(p.x, p.z);

        const float step = 10.0f; // uma árvore candidata por célula de 10 m
        float limit = ground->minHeight() + 0.85f * (ground->maxHeight() - ground->minHeight());
        std::vector<glm::vec4> trees; // xyz = posição, w = escala

        for (int j = int(glm::floor((eye.y - r) / step)); j * step < eye.y + r; ++j)
            for (int i = int(glm::floor((eye.x - r) / step)); i * step < eye.x + r; ++i) {
                // O "hash" dá sempre os mesmos números para a mesma célula
                float x = (i + hashValue(i + seed, j)) * step;
                float z = (j + hashValue(i, j + seed)) * step;
                if (glm::distance(eye, glm::vec2(x, z)) > r) continue;
                if (glm::abs(x) > ground->sizeX() / 2 - 5 || glm::abs(z) > ground->sizeZ() / 2 - 5) continue;

                float d = 1e9f; // distância à trilha
                for (const glm::vec2& p : close) d = glm::min(d, glm::distance(p, glm::vec2(x, z)));
                if (d < 10.0f) continue;

                float scale = 1.0f + 0.4f * hashValue(i + 31, j + seed); // grandes junto à trilha
                if (d >= 40.0f) {
                    // Longe da trilha: menos árvores, mais pequenas e com grandes clareiras
                    if (hashValue(i + seed, j + 77) > 0.45f) continue;
                    if (hashValue(int(glm::floor(x / 150)) + seed, int(glm::floor(z / 150))) < 0.2f) continue;
                    scale -= 0.3f;
                }

                // Só na parte verde: nem no alto nem em encostas íngremes
                float y = ground->height(x, z);
                if (y > limit) continue;
                if (glm::abs(ground->height(x + 5, z) - ground->height(x - 5, z)) > 7.0f ||
                    glm::abs(ground->height(x, z + 5) - ground->height(x, z - 5)) > 7.0f) continue;

                trees.emplace_back(x, y - 0.2f, z, scale);
            }

        total = static_cast<GLuint>(trees.size());
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, all);
        glBufferData(GL_SHADER_STORAGE_BUFFER, total * sizeof(glm::vec4), trees.data(), GL_DYNAMIC_DRAW);
    }

    void render(const glm::mat4& viewProj, const glm::vec3& eye, float zoom) {
        // Com zoom in (zoom menor), o alcance aumenta, até 900 m
        float scale = 0.577f / zoom;
        float maxDistance = glm::min(600.0f * scale, 900.0f);

        // Gerar de novo só quando a câmara anda 30 m ou o alcance muda muito
        glm::vec2 here(eye.x, eye.z);
        if (glm::distance(here, centre) > 30.0f || glm::abs(maxDistance + 30.0f - radius) > 60.0f) {
            centre = here;
            radius = maxDistance + 30.0f;
            generate(centre, radius);
        }
        if (total == 0) return;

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
        glUniform1f(glGetUniformLocation(cull, "uNearDistance"), 80.0f * scale);
        glUniform1f(glGetUniformLocation(cull, "uMaxDistance"), maxDistance);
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