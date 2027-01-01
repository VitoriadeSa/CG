#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

// Transferência de buffers e criação de texturas de imagem (GPU)

// Copia um vetor de pontos 3D para um SSBO no binding 0 (alinhado com vec4 para o std430)
inline void uploadPoints(const std::vector<glm::vec3>& points) {
	// Promove vec3 para vec4 com w=1.0f para respeitar o alinhamento do shader storage buffer
    std::vector<glm::vec4> data;
    for (const glm::vec3& p : points) data.emplace_back(p, 1.0f);
    GLuint buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, data.size() * sizeof(glm::vec4), data.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffer);
}

// Cria uma textura vazia configurada para escrita direta por compute shader (unidade de imagem 0)
inline GLuint imageTexture(int width, int height, int levels, GLenum format) {
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexStorage2D(GL_TEXTURE_2D, levels, format, width, height);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glBindImageTexture(0, id, 0, GL_FALSE, 0, GL_WRITE_ONLY, format);
    return id;
}

// Pipelines de Compute Shaders (máscara do trilho e normais do terreno)

// Gera em GPU a textura de máscara do trilho (2048x2048, GL_R8) com mipmaps
inline GLuint computeTrail(GLuint program, const std::vector<glm::vec3>& path, float sizeX, float sizeZ) {
    const int N = 2048;
    uploadPoints(path);
    GLuint texture = imageTexture(N, N, 12, GL_R8);
    glUseProgram(program);
    glUniform2f(glGetUniformLocation(program, "uSize"), sizeX, sizeZ);
	// Grupos de trabalho de 16x16 cobrem exatamente a grelha N x N
    glDispatchCompute(N / 16, N / 16, 1);
	// Garante que a escrita no compute shader termina antes de gerar mipmaps e amostrar na renderização
    glMemoryBarrier(GL_TEXTURE_UPDATE_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    glGenerateMipmap(GL_TEXTURE_2D);
    return texture;
}

// Calcula em GPU o mapa de normais do terreno (GL_RGBA16F) a partir da grelha de vértices
inline GLuint computeNormals(GLuint program, const std::vector<glm::vec3>& vertices, int width, int height, float spacing) {
    uploadPoints(vertices);
    GLuint texture = imageTexture(width, height, 1, GL_RGBA16F);
    glUseProgram(program);
    glUniform1f(glGetUniformLocation(program, "uSpacing"), spacing);
	// Arredonda para cima para cobrir dimensões que não sejam múltiplas de 8
    glDispatchCompute((width + 7) / 8, (height + 7) / 8, 1);
	// Sincroniza a escrita da imagem antes de ser lida pelos shaders gráficos
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
    return texture;
}