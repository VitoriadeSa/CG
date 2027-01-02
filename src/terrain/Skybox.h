#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

// Céus gerados pelo programa 

// Número entre 0 e 1, sempre igual para o mesmo ponto da grelha
inline float hashValue(int x, int y) {
    unsigned h = unsigned(x) * 374761393u + unsigned(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (h & 1023u) / 1023.0f;
}

// Ruído suave: interpola os valores dos 4 cantos
inline float smoothNoise(glm::vec2 p) {
    glm::ivec2 i(glm::floor(p));
    glm::vec2 f = glm::fract(p);
    f = f * f * (3.0f - 2.0f * f);
    return glm::mix(glm::mix(hashValue(i.x, i.y), hashValue(i.x + 1, i.y), f.x),
                    glm::mix(hashValue(i.x, i.y + 1), hashValue(i.x + 1, i.y + 1), f.x), f.y);
}

// Várias camadas de ruído, para as nuvens
inline float cloudNoise(glm::vec2 p) {
    float sum = 0.0f, weight = 0.5f;
    for (int i = 0; i < 5; ++i) {
        sum += weight * smoothNoise(p);
        p *= 2.0f;
        weight *= 0.5f;
    }
    return sum;
}

// Cor do céu na direção d (mode: 0 dia, 1 pôr do sol, 2 noite, 3 nascer do sol)
inline glm::vec3 skyColor(const glm::vec3& d, int mode) {
    const glm::vec3 mountain[4] = {{0.35f, 0.45f, 0.58f}, {0.22f, 0.14f, 0.22f},
                                   {0.02f, 0.03f, 0.06f}, {0.35f, 0.3f, 0.48f}};
    const glm::vec3 horizon[4] = {{0.75f, 0.85f, 0.95f}, {1.0f, 0.55f, 0.25f},
                                  {0.06f, 0.08f, 0.16f}, {1.0f, 0.72f, 0.55f}};
    const glm::vec3 zenith[4] = {{0.2f, 0.45f, 0.85f}, {0.25f, 0.2f, 0.45f},
                                 {0.01f, 0.01f, 0.05f}, {0.35f, 0.55f, 0.85f}};
    const glm::vec3 clouds[4] = {{1.0f, 1.0f, 1.0f}, {1.0f, 0.6f, 0.5f},
                                 {0.08f, 0.09f, 0.14f}, {1.0f, 0.82f, 0.75f}};
    // Altura do sol (ou da lua) e a sua cor, em cada ambiente
    const float height[4] = {0.35f, 0.2f, 0.35f, 0.22f};
    const glm::vec3 light[4] = {{1.0f, 0.85f, 0.5f}, {1.0f, 0.55f, 0.2f},
                                {0.85f, 0.88f, 1.0f}, {1.0f, 0.8f, 0.5f}};

    // Montanhas ao longe
    glm::vec2 around = glm::normalize(glm::vec2(d.x, d.z));
    float ridge = 0.03f + 0.12f * smoothNoise(around * 4.0f) + 0.03f * smoothNoise(around * 17.0f);
    if (d.y < ridge) return mountain[mode];

    glm::vec3 color = glm::mix(horizon[mode], zenith[mode], glm::clamp(d.y * 1.5f, 0.0f, 1.0f));
    float cloud = glm::smoothstep(0.48f, 0.70f, cloudNoise(glm::vec2(d.x, d.z) / (d.y + 0.15f) * 1.5f));
    color = glm::mix(color, clouds[mode], cloud);

    // Sol ou lua: disco com um brilho à volta
    glm::vec3 sun = glm::normalize(glm::vec3(0.6f, height[mode], 0.4f));
    float facing = glm::max(glm::dot(d, sun), 0.0f);
    float disc = glm::smoothstep(0.9990f, 0.9994f, facing);
    float glow = mode == 2 ? 0.1f : 0.4f;
    color += light[mode] * (disc + glow * glm::pow(facing, 150.0f)) * (1.0f - 0.7f * cloud);

    // Estrelas: poucas células da direção acendem
    if (mode == 2) {
        glm::ivec3 c(glm::floor(d * 180.0f));
        if (hashValue(c.x * 31 + c.z, c.y * 17 + c.z) > 0.997f) color += glm::vec3(0.8f * (1.0f - cloud));
    }
    return glm::clamp(color, 0.0f, 1.0f);
}

// Cubemap: as 6 faces de um cubo à volta da câmara
inline GLuint makeSkyCube(int mode) {
    const int N = 384;
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);

    for (int face = 0; face < 6; ++face) {
        std::vector<unsigned char> data;
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                float s = 2.0f * (x + 0.5f) / N - 1.0f, t = 2.0f * (y + 0.5f) / N - 1.0f;
                const glm::vec3 dirs[6] = {{1, -t, -s}, {-1, -t, s}, {s, 1, t},
                                           {s, -1, -t}, {s, -t, 1}, {-s, -t, -1}};
                glm::vec3 color = skyColor(glm::normalize(dirs[face]), mode);
                for (int k = 0; k < 3; ++k) data.push_back(static_cast<unsigned char>(color[k] * 255));
            }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGB8, N, N, 0,
                     GL_RGB, GL_UNSIGNED_BYTE, data.data());
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return id;
}