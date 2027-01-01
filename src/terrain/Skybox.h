#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

// Geração procedural de um skybox cubemap (céu, nuvens, montanhas e sol).

// Funções de ruído procedural (hash, interpolação suave e fBm)

// Gera um valor pseudoaleatório determinístico em [0, 1] para cada coordenada inteira da grelha
inline float hashValue(int x, int y) {
    unsigned h = unsigned(x) * 374761393u + unsigned(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (h & 1023u) / 1023.0f;
}

// Avalia ruído 2D interpolado bilinearmente com curva de suavização (smoothstep)
inline float smoothNoise(glm::vec2 p) {
    glm::ivec2 i(glm::floor(p));
    glm::vec2 f = glm::fract(p);
	// Curva Hermite 3t^2 - 2t^3 para transições mais suaves entre células
    f = f * f * (3.0f - 2.0f * f); 
    return glm::mix(glm::mix(hashValue(i.x, i.y), hashValue(i.x + 1, i.y), f.x),
                    glm::mix(hashValue(i.x, i.y + 1), hashValue(i.x + 1, i.y + 1), f.x), f.y);
}

// Sobrepõe 5 oitavas de ruído (fBm simplificado) para gerar padrões de nuvens
inline float cloudNoise(glm::vec2 p) {
    float sum = 0.0f, weight = 0.5f;
    for (int i = 0; i < 5; ++i) {
        sum += weight * smoothNoise(p);
		// Cada oitava duplica a frequência e reduz o peso pela metade
        p *= 2.0f;
        weight *= 0.5f;
    }
    return sum;
}

// Modelo atmosférico e criação do cubemap OpenGL

// Calcula a cor RGB do céu numa direção unitária d (horizonte, montanhas, nuvens e sol)
inline glm::vec3 skyColor(const glm::vec3& d) {
	// Direção do sol alinhada com a iluminação usada nos shaders da cena
    const glm::vec3 sun = glm::normalize(glm::vec3(0.6f, 0.35f, 0.4f)); 

	// Perfil angular da linha do horizonte para simular serras distantes
    glm::vec2 around = glm::normalize(glm::vec2(d.x, d.z));
    float ridge = 0.03f + 0.12f * smoothNoise(around * 4.0f) + 0.03f * smoothNoise(around * 17.0f);
    if (d.y < ridge) return {0.35f, 0.45f, 0.58f};
	// Gradiente vertical entre o horizonte claro e o zénite azul
    glm::vec3 color = glm::mix(glm::vec3(0.75f, 0.85f, 0.95f), glm::vec3(0.20f, 0.45f, 0.85f),
                               glm::clamp(d.y * 1.5f, 0.0f, 1.0f));
	// Projeção planar para esticar as nuvens ao longo do céu
    glm::vec2 p = glm::vec2(d.x, d.z) / (d.y + 0.15f);
    float cloud = glm::smoothstep(0.48f, 0.70f, cloudNoise(p * 1.5f));
    color = glm::mix(color, glm::vec3(1.0f), cloud);

    // Disco solar, halo difuso e atenuação parcial quando há nuvens à frente
    float facing = glm::max(glm::dot(d, sun), 0.0f);
    float disc = glm::smoothstep(0.9990f, 0.9994f, facing);
    float glow = 0.4f * glm::pow(facing, 150.0f);
    color += glm::vec3(1.0f, 0.85f, 0.5f) * (disc + glow) * (1.0f - 0.7f * cloud);
    return glm::clamp(color, 0.0f, 1.0f);
}

// Gera e preenche uma textura GL_TEXTURE_CUBE_MAP (512x512 por face) na GPU
inline GLuint makeSkyCube() {
    const int N = 512;
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);

    for (int face = 0; face < 6; ++face) {
        std::vector<unsigned char> data;
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
				// Converte coordenadas de píxel para [-1, 1] e mapeia a direção da face do cubo
                float s = 2.0f * (x + 0.5f) / N - 1.0f, t = 2.0f * (y + 0.5f) / N - 1.0f;
                const glm::vec3 dirs[6] = {{1, -t, -s}, {-1, -t, s}, {s, 1, t},
                                           {s, -1, -t}, {s, -t, 1}, {-s, -t, -1}};
                glm::vec3 color = skyColor(glm::normalize(dirs[face]));
                for (int k = 0; k < 3; ++k) data.push_back(static_cast<unsigned char>(color[k] * 255));
            }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGB8, N, N, 0,
                     GL_RGB, GL_UNSIGNED_BYTE, data.data());
    }
	
	// Filtragem linear e clamp nas arestas para evitar costuras visíveis entre faces
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return id;
}