#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

// Copies points to a shader storage buffer at binding 0
inline void uploadPoints(const std::vector<glm::vec3>& points) {
    std::vector<glm::vec4> data;
    for (const glm::vec3& p : points) data.emplace_back(p, 1.0f);
    GLuint buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, data.size() * sizeof(glm::vec4), data.data(), GL_STATIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffer);
}

// Empty texture that a compute shader can write to (image unit 0)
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

inline GLuint computeTrail(GLuint program, const std::vector<glm::vec3>& path, float sizeX, float sizeZ) {
    const int N = 2048;
    uploadPoints(path);
    GLuint texture = imageTexture(N, N, 12, GL_R8);
    glUseProgram(program);
    glUniform2f(glGetUniformLocation(program, "uSize"), sizeX, sizeZ);
    glDispatchCompute(N / 16, N / 16, 1);
    glMemoryBarrier(GL_TEXTURE_UPDATE_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
    glGenerateMipmap(GL_TEXTURE_2D);
    return texture;
}

inline GLuint computeNormals(GLuint program, const std::vector<glm::vec3>& vertices,
                             int width, int height, float spacing) {
    uploadPoints(vertices);
    GLuint texture = imageTexture(width, height, 1, GL_RGBA16F);
    glUseProgram(program);
    glUniform1f(glGetUniformLocation(program, "uSpacing"), spacing);
    glDispatchCompute((width + 7) / 8, (height + 7) / 8, 1);
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
    return texture;
}