#include "Terrain.h"
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>
#include <fstream>
#include <iostream>

bool Terrain::load(const std::string& folder) {
    std::ifstream info(folder + "/terrain.txt"); // spacing minHeight maxHeight
    if (!(info >> spacing >> low >> high)) {
        std::cerr << "Cannot read " << folder << "/terrain.txt\n";
        return false;
    }
    int channels;
    std::string path = folder + "/heightmap.png";
    unsigned short* pixels = stbi_load_16(path.c_str(), &width, &rows, &channels, 1);
    if (!pixels || width < 2 || rows < 2) {
        std::cerr << "Cannot read " << path << "\n";
        return false;
    }
    heights.resize(size_t(width) * rows);
    for (size_t i = 0; i < heights.size(); ++i)
        heights[i] = low + pixels[i] / 65535.0f * (high - low);
    stbi_image_free(pixels);
    std::cout << "Terrain " << width << " x " << rows << ", " << sizeX() << " x " << sizeZ() << " m\n";
    return true;
}

float Terrain::height(float x, float z) const {
    float col = glm::clamp((x + sizeX() / 2) / spacing, 0.0f, float(width - 1));
    float row = glm::clamp((z + sizeZ() / 2) / spacing, 0.0f, float(rows - 1));
    int c = glm::min(int(col), width - 2), r = glm::min(int(row), rows - 2);
    float fc = col - c, fr = row - r;
    const float* p = &heights[size_t(r) * width + c];
    // Same two triangles as in indices()
    if (fc + fr <= 1.0f)
        return p[0] + fc * (p[1] - p[0]) + fr * (p[width] - p[0]);
    return p[width + 1] + (1 - fc) * (p[width] - p[width + 1]) + (1 - fr) * (p[1] - p[width + 1]);
}

std::vector<glm::vec3> Terrain::vertices() const {
    std::vector<glm::vec3> v;
    v.reserve(heights.size());
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < width; ++c)
            v.emplace_back(c * spacing - sizeX() / 2, heights[size_t(r) * width + c],
                           r * spacing - sizeZ() / 2);
    return v;
}

std::vector<unsigned int> Terrain::indices() const {
    std::vector<unsigned int> out;
    out.reserve(size_t(width - 1) * (rows - 1) * 6);
    for (int r = 0; r < rows - 1; ++r)
        for (int c = 0; c < width - 1; ++c) {
            unsigned int i = r * width + c;
            out.insert(out.end(), {i, i + width, i + 1, i + 1, i + width, i + width + 1});
        }
    return out;
}