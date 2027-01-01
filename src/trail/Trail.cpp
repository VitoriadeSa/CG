#include "Trail.h"
#include <fstream>
#include <iostream>

// Carregar os pontos de controlo e construir a curva

Trail::Trail(const Terrain& ground, const std::string& file) : terrain(ground) {
    std::ifstream in(file);
    float u, v;
    while (in >> u >> v)
        points.emplace_back((u - 0.5f) * terrain.sizeX(), 0.0f, (v - 0.5f) * terrain.sizeZ());
    if (!valid()) { std::cerr << "Sao precisos 2 pontos em " << file << "\n"; return; }
    spline.BuildSpline(points);
    // Altura dos marcadores: 3 m acima do terreno
    for (glm::vec3& p : points) p.y = terrain.height(p.x, p.z) + 3.0f;
}

// Posição P(t) 

glm::vec3 Trail::onGround(float u) const {
    // A spline mede em comprimento, por isso u (0 a 1) é multiplicado pelo total
    glm::vec3 p = spline.Evaluate(u * spline.GetMaxT());
    p.y = terrain.height(p.x, p.z);
    return p;
}

glm::vec3 Trail::position() const {
    // "side" é o vetor perpendicular ao caminho, para a direita
    glm::vec3 side = glm::normalize(glm::cross(tangent(), glm::vec3(0, 1, 0)));
    glm::vec3 p = onGround(t) + side * offset;
    p.y = terrain.height(p.x, p.z);
    return p;
}

// Orientação 

glm::vec3 Trail::tangent() const {
    // T(t) = P'(t): derivada da spline, que dá a direção em x e z
    glm::vec3 d = spline.Derivative(t * spline.GetMaxT());
    glm::vec2 dir = glm::normalize(glm::vec2(d.x, d.z));

    // A spline é plana, por isso a inclinação vem do terreno (4 m para cada lado)
    glm::vec3 p = onGround(t);
    float rise = (terrain.height(p.x + dir.x * 4.0f, p.z + dir.y * 4.0f) -
                  terrain.height(p.x - dir.x * 4.0f, p.z - dir.y * 4.0f)) / 8.0f;

    return glm::normalize(glm::vec3(dir.x, rise, dir.y));
}

glm::vec3 Trail::lookDirection() const {
    // Alvo P(t + Δt): Δt corresponde a 10 m à frente
    float ahead = t + 10.0f / spline.GetMaxT();
    if (ahead > 1.0f) return tangent(); // perto da chegada não há mais curva
    return glm::normalize(onGround(ahead) - onGround(t));
}

// Movimento

void Trail::steer(float amount) {
    // O desvio não passa da borda (4.51 fica logo acima do limite de offTrail)
    offset = glm::clamp(offset + amount, -4.51f, 4.51f);
}

void Trail::advance(float speed, float deltaTime) {
    // |dP/dt| diz quantos metros vale uma unidade de t
    float metres = glm::length(spline.Derivative(t * spline.GetMaxT())) * spline.GetMaxT();
    t = glm::min(t + speed * deltaTime / glm::max(metres, 1.0f), 1.0f);
}

std::vector<glm::vec3> Trail::sample(int count) const {
    std::vector<glm::vec3> out;
    for (int i = 0; i <= count; ++i)
        out.push_back(onGround(float(i) / count) + glm::vec3(0, 1.5f, 0));
    return out;
}