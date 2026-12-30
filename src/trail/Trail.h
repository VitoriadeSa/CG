#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "Spline.h"
#include "../terrain/Terrain.h"

class Trail {
public:
    // Reads "u v" points from file: 0..1 across the heightmap, from its top-left corner
    Trail(const Terrain& terrain, const std::string& file);
    bool valid() const { return points.size() >= 2; }

    void advance(float speed, float deltaTime);
    // Moves sideways. Returns true if the bike hit the edge of the trail
    bool steer(float amount);

    bool finished() const { return t >= spline.GetMaxT(); }
    void restart() { t = 0.0f; offset = 0.0f; }

    glm::vec3 position() const; // P(t) plus the sideways offset
    glm::vec3 tangent() const;

    std::vector<glm::vec3> sample(int count) const;
    const std::vector<glm::vec3>& controlPoints() const { return points; }

private:
    glm::vec3 onGround(float s) const;

    const Terrain& terrain;
    std::vector<glm::vec3> points;
    NaturalCubicSpline3D spline;
    float t = 0.0f;
    float offset = 0.0f; // metres from the centre of the trail
};