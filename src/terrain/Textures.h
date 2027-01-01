#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <cstdlib>
#include <vector>

// Upload genérico de texturas quadradas com mipmaps

// Envia uma imagem quadrada para a GPU, gera mipmaps e configura filtragem/repetição
inline GLuint makeTexture(int size, GLint internal, GLenum format, const std::vector<unsigned char>& data, GLint wrap) {
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, size, size, 0, format, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return id;
}

// Texturas procedurais de superfície e máscara do trilho

// Gera uma textura repetível (256x256) com cor base, blocos de variação e grão aleatório
inline GLuint noiseTexture(const glm::vec3& color) {
    const int N = 256;
    std::vector<float> blocks(32 * 32);
    for (float& b : blocks) b = float(std::rand()) / RAND_MAX;

    std::vector<unsigned char> data;
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            float grain = float(std::rand()) / RAND_MAX;
			// Combina grão fino por píxel com blocos de 8x8 para evitar aspeto uniforme
            float shade = 0.75f + 0.25f * grain + 0.25f * blocks[(y / 8) * 32 + x / 8];
            for (int k = 0; k < 3; ++k)
                data.push_back(static_cast<unsigned char>(glm::clamp(color[k] * shade, 0.0f, 1.0f) * 255));
        }
    return makeTexture(N, GL_RGB8, GL_RGB, data, GL_REPEAT);
}

// Rasteriza a máscara do trilho (2048x2048, GL_R8) em CPU: branco no percurso, preto fora
inline GLuint trailTexture(const std::vector<glm::vec3>& path, float sizeX, float sizeZ) {
    const int N = 2048;
    const float radius = 6.0f; // Metade da largura do trilho, em metros
    float stepX = sizeX / N, stepZ = sizeZ / N;
	// Raio de busca em texéis (+1 para incluir a borda arredondada da vizinhança)
    int rx = int(radius / stepX) + 1, rz = int(radius / stepZ) + 1;
    std::vector<unsigned char> mask(N * N, 0);

    for (const glm::vec3& p : path) {
        int cx = int((p.x / sizeX + 0.5f) * N), cz = int((p.z / sizeZ + 0.5f) * N);
        for (int z = cz - rz; z <= cz + rz; ++z)
            for (int x = cx - rx; x <= cx + rx; ++x) {
                if (x < 0 || z < 0 || x >= N || z >= N) continue;
                glm::vec2 texel((x + 0.5f) * stepX - sizeX / 2, (z + 0.5f) * stepZ - sizeZ / 2);
                float d = glm::distance(texel, glm::vec2(p.x, p.z));
				// Transição suave de 3 m na borda do trilho, mantendo o máximo acumulado
                unsigned char v = static_cast<unsigned char>(glm::clamp((radius - d) / 3.0f, 0.0f, 1.0f) * 255);
                if (v > mask[z * N + x]) mask[z * N + x] = v;
            }
    }
    return makeTexture(N, GL_R8, GL_RED, mask, GL_CLAMP_TO_EDGE);
}