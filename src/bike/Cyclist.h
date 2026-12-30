#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <iostream>
#include <string>
#include <vector>
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include <stb/stb_image.h>

// Side view: vec2(x, y) below means (z, y) of the model
struct Bone {
    glm::vec2 from, to, u, U;
    float stretch;
    Bone(glm::vec2 a, glm::vec2 b, glm::vec2 c, glm::vec2 d)
        : from(a), to(c), u(glm::normalize(b - a)), U(glm::normalize(d - c)),
          stretch(glm::length(d - c) / glm::length(b - a)) {}
    static glm::vec2 perp(glm::vec2 v) { return {-v.y, v.x}; }
    glm::vec2 point(glm::vec2 p) const {
        return to + U * (glm::dot(p - from, u) * stretch) + perp(U) * glm::dot(p - from, perp(u));
    }
    glm::vec2 turn(glm::vec2 n) const { return U * glm::dot(n, u) + perp(U) * glm::dot(n, perp(u)); }
};

// Goes once around a circle while f goes from 0 to 1 (no trigonometry)
inline glm::vec2 circle(float f) {
    auto wave = [](float x) { return glm::abs(4.0f * glm::fract(x) - 2.0f) - 1.0f; };
    return glm::normalize(glm::vec2(wave(f), wave(f + 0.25f)));
}

inline float segmentDistance(glm::vec2 p, glm::vec2 a, glm::vec2 b) {
    float k = glm::clamp(glm::dot(p - a, b - a) / glm::dot(b - a, b - a), 0.0f, 1.0f);
    return glm::distance(p, a + (b - a) * k);
}

struct Cyclist {
    GLuint vao = 0, vbo = 0, texture = 0;
    GLsizei count = 0;
    float lift = 0.0f;       // height needed to put the wheels on the ground
    std::vector<float> rest; // position, normal, texture coordinate

    bool load(const std::string& folder) {
        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;
        std::string warn, err;
        std::string obj = folder + "/cyclist.obj";
        if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, obj.c_str(), folder.c_str())) {
            std::cerr << "Cannot load " << obj << " " << err << "\n";
            return false;
        }
        float lowest = 0.0f;
        for (const auto& shape : shapes)
            for (const auto& i : shape.mesh.indices) {
                for (int k = 0; k < 3; ++k) rest.push_back(attrib.vertices[3 * i.vertex_index + k]);
                for (int k = 0; k < 3; ++k) rest.push_back(attrib.normals[3 * i.normal_index + k]);
                rest.push_back(attrib.texcoords[2 * i.texcoord_index]);
                rest.push_back(1.0f - attrib.texcoords[2 * i.texcoord_index + 1]);
                lowest = glm::min(lowest, attrib.vertices[3 * i.vertex_index + 1]);
            }
        lift = -lowest;
        count = static_cast<GLsizei>(rest.size() / 8);

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, rest.size() * sizeof(float), rest.data(), GL_DYNAMIC_DRAW);
        const int sizes[3] = {3, 3, 2}, starts[3] = {0, 3, 6};
        for (int a = 0; a < 3; ++a) {
            glVertexAttribPointer(a, sizes[a], GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                                  reinterpret_cast<void*>(starts[a] * sizeof(float)));
            glEnableVertexAttribArray(a);
        }

        int w, h, channels;
        std::string png = folder + "/cyclist_gear.png";
        unsigned char* pixels = stbi_load(png.c_str(), &w, &h, &channels, 3);
        if (!pixels) { std::cerr << "Cannot read " << png << "\n"; return false; }
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(pixels);
        return true;
    }

    // f from 0 to 1 is one turn of the pedals. The numbers come from this model
    void animate(float f) {
        const glm::vec2 crank(-0.115f, -0.655f), hip(-0.27f, 0.04f), ankleOffset(-0.03f, 0.11f);
        const glm::vec2 knee[2] = {{0.045f, -0.03f}, {-0.10f, -0.24f}};     // left, right
        const glm::vec2 pedal[2] = {{-0.155f, -0.48f}, {-0.125f, -0.835f}};
        const float thighLength = 0.33f, shinLength = 0.47f;

        glm::vec2 newPedal[2], newKnee[2], newAnkle[2];
        for (int s = 0; s < 2; ++s) {
            newPedal[s] = crank + circle(f + (s == 0 ? 0.75f : 0.25f)) * 0.18f;
            newAnkle[s] = newPedal[s] + ankleOffset;
            // Knee: where the thigh circle and the shin circle cross
            glm::vec2 d = newAnkle[s] - hip;
            float D = glm::length(d);
            float a = (thighLength * thighLength - shinLength * shinLength + D * D) / (2.0f * D);
            float side = glm::sqrt(glm::max(thighLength * thighLength - a * a, 0.0f));
            newKnee[s] = hip + d / D * a + Bone::perp(d / D) * side;
        }

        std::vector<float> data = rest;
        for (int i = 0; i < count; ++i) {
            float* v = &data[i * 8];
            int t = i / 3; // triangle number: tells which part of the model it is
            glm::vec2 p(v[2], v[1]), n(v[5], v[4]), q = p, m = n;
            int s = v[0] > 0.0f ? 1 : 0;

            if (t < 560 && p.y < 0.12f && p.x < 0.17f) { // legs and feet
                glm::vec2 ankle = pedal[s] + ankleOffset;
                Bone thigh(hip, knee[s], hip, newKnee[s]);
                Bone shin(knee[s], ankle, newKnee[s], newAnkle[s]);
                if (p.y < ankle.y + 0.03f && glm::distance(p, ankle) < 0.2f) {
                    q = p + newAnkle[s] - ankle;
                } else if (segmentDistance(p, knee[s], ankle) < segmentDistance(p, hip, knee[s])) {
                    q = shin.point(p);
                    m = shin.turn(n);
                } else { // blend near the hip so the shorts do not tear
                    glm::vec2 bone = knee[s] - hip;
                    float w = glm::clamp(2.0f * glm::dot(p - hip, bone) / glm::dot(bone, bone), 0.0f, 1.0f);
                    q = glm::mix(p, thigh.point(p), w);
                    m = glm::mix(n, thigh.turn(n), w);
                }
            } else if (t >= 1018 && t < 1082) { // knee pads
                int k = t < 1050 ? 0 : 1;
                q = p + newKnee[k] - knee[k];
            } else if ((t >= 922 && t < 928) || (t >= 934 && t < 940)) { // cranks
                int k = t < 928 ? 0 : 1;
                Bone arm(crank, pedal[k], crank, newPedal[k]);
                q = arm.point(p);
                m = arm.turn(n);
            } else if ((t >= 928 && t < 934) || (t >= 940 && t < 946)) { // pedals
                int k = t < 934 ? 0 : 1;
                q = p + newPedal[k] - pedal[k];
            } else if ((t >= 560 && t < 676) || (t >= 688 && t < 804)) { // wheels
                glm::vec2 hub(t < 676 ? -0.575f : 0.585f, -0.575f);
                Bone wheel(hub, hub + glm::vec2(1, 0), hub, hub + circle(f));
                q = wheel.point(p);
                m = wheel.turn(n);
            }
            v[2] = q.x; v[1] = q.y;
            v[5] = m.x; v[4] = m.y;
        }
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, data.size() * sizeof(float), data.data());
    }

    void draw() const {
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, count);
    }
};