#include "Trail.h"
#include <fstream>
#include <iostream>

// Carregar os pontos e construir a curva

Trail::Trail(const Terrain& ground, const std::string& file) : terrain(ground) {
    std::ifstream in(file);
    float u, v;
    while (in >> u >> v)
        points.emplace_back((u - 0.5f) * terrain.sizeX(), 0.0f, (v - 0.5f) * terrain.sizeZ());
    if (!valid()) { std::cerr << "Sao precisos 2 pontos em " << file << "\n"; return; }
    spline.BuildSpline(points);
    for (glm::vec3& p : points) p.y = terrain.height(p.x, p.z) + 3.0f;
}

// Posicao e direcao

glm::vec3 Trail::onGround(float s) const {
    glm::vec3 p = spline.Evaluate(s);
    p.y = terrain.height(p.x, p.z);
    return p;
}

glm::vec3 Trail::position() const {
    // "side" e o vetor perpendicular ao caminho, para a direita
    glm::vec3 side = glm::normalize(glm::cross(tangent(), glm::vec3(0, 1, 0)));
    glm::vec3 p = onGround(t) + side * offset;
    p.y = terrain.height(p.x, p.z);
    return p;
}

glm::vec3 Trail::tangent() const {
    // Tangente aproximada por dois pontos proximos sobre o terreno
    float a = glm::max(t - 2.0f, 0.0f), b = glm::min(t + 2.0f, spline.GetMaxT());
    return glm::normalize(onGround(b) - onGround(a));
}

// Movimento

void Trail::steer(float amount) {
    offset = glm::clamp(offset + amount, -8.0f, 8.0f);
}

void Trail::advance(float speed, float deltaTime) {
    // Dividir por |P'(t)| mantem a velocidade constante em metros por segundo
    float rate = glm::length(spline.Derivative(t));
    t = glm::min(t + speed * deltaTime / glm::max(rate, 0.1f), spline.GetMaxT());
}

std::vector<glm::vec3> Trail::sample(int count) const {
    std::vector<glm::vec3> out;
    for (int i = 0; i <= count; ++i)
        out.push_back(onGround(spline.GetMaxT() * i / count) + glm::vec3(0, 1.5f, 0));
    return out;
}