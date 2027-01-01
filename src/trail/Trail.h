#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "Spline.h"
#include "../terrain/Terrain.h"

// Trilha: curva spline assente no terreno

class Trail {
public:
    // Le pontos "u v" (0 a 1 sobre o mapa, a partir do canto superior esquerdo)
    Trail(const Terrain& terrain, const std::string& file);
    bool valid() const { return points.size() >= 2; }

    void advance(float speed, float deltaTime);
    void steer(float amount); // desvio lateral em metros

    bool offTrail() const { 
		return glm::abs(offset) > 4.0f; 
		}
    bool finished() const { 
		return t >= spline.GetMaxT(); 
		}
    void restart() { 
		t = 0.0f; 
		offset = 0.0f; 
	}

    glm::vec3 position() const;
    glm::vec3 tangent() const;

    std::vector<glm::vec3> sample(int count) const;
    const std::vector<glm::vec3>& controlPoints() const { return points; }

private:
    glm::vec3 onGround(float s) const;

    const Terrain& terrain;
    std::vector<glm::vec3> points;
    NaturalCubicSpline3D spline;
    float t = 0.0f; // posicao ao longo da curva
    float offset = 0.0f; // metros desde o centro da trilha
};