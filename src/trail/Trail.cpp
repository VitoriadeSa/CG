#include "Trail.h"
#include <fstream>
#include <iostream>

Trail::Trail(const Terrain& ground, const std::string& file) : terrain(ground) {
    std::ifstream in(file);
    float u, v;
    while (in >> u >> v)
        points.emplace_back((u - 0.5f) * terrain.sizeX(), 0.0f, (v - 0.5f) * terrain.sizeZ());
    if (!valid()) { std::cerr << "Need at least 2 points in " << file << "\n"; return; }
    spline.BuildSpline(points);
    for (glm::vec3& p : points) p.y = terrain.height(p.x, p.z) + 3.0f;
}

glm::vec3 Trail::onGround(float s) const {
    glm::vec3 p = spline.Evaluate(s);
    p.y = terrain.height(p.x, p.z);
    return p;
}

glm::vec3 Trail::position() const {
    glm::vec3 side = glm::normalize(glm::cross(tangent(), glm::vec3(0, 1, 0)));
    glm::vec3 p = onGround(t) + side * offset;
    p.y = terrain.height(p.x, p.z);
    return p;
}

glm::vec3 Trail::tangent() const {
    float a = glm::max(t - 2.0f, 0.0f), b = glm::min(t + 2.0f, spline.GetMaxT());
    return glm::normalize(onGround(b) - onGround(a));
}

bool Trail::steer(float amount) {
    const float limit = 4.0f; // collision distance from the centre
    float wanted = offset + amount;
    offset = glm::clamp(wanted, -limit, limit);
    return offset != wanted;
}

void Trail::advance(float speed, float deltaTime) {
    float rate = glm::length(spline.Derivative(t));
    t += speed * deltaTime / glm::max(rate, 0.1f);
    if (t > spline.GetMaxT()) t = 0.0f;
}

std::vector<glm::vec3> Trail::sample(int count) const {
    std::vector<glm::vec3> out;
    for (int i = 0; i <= count; ++i)
        out.push_back(onGround(spline.GetMaxT() * i / count) + glm::vec3(0, 1.5f, 0));
    return out;
}