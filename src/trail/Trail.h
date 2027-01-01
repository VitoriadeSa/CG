#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "Spline.h"
#include "../terrain/Terrain.h"

// Trilha: curva P(t) assente no terreno, com t de 0 a 1 

class Trail {
public:
    // Lê pontos "u v" (0 a 1 sobre o mapa, a partir do canto superior esquerdo)
    Trail(const Terrain& terrain, const std::string& file);
    bool valid() const { return points.size() >= 2; }

    void advance(float speed, float deltaTime); // avança t ao longo da curva
    void steer(float amount); // desvio lateral em metros

    // Borda visível da trilha: 4.5 m do centro
    bool offTrail() const { return glm::abs(offset) > 4.5f; }
    bool finished() const { return t >= 1.0f; }
    void restart() { t = 0.0f; offset = 0.0f; }

    glm::vec3 position() const; // P(t), com o desvio lateral
    glm::vec3 tangent() const; // T(t) = P'(t), normalizada
    glm::vec3 lookDirection() const; // de P(t) para P(t + Δt)

    std::vector<glm::vec3> sample(int count) const; // pontos ao longo da curva
    const std::vector<glm::vec3>& controlPoints() const { return points; }

private:
    glm::vec3 onGround(float u) const; // P(u), com u de 0 a 1

    const Terrain& terrain;
    std::vector<glm::vec3> points;
    NaturalCubicSpline3D spline;
    float t = 0.0f; // parâmetro da curva, de 0 a 1
    float offset = 0.0f; // metros desde o centro da trilha
};