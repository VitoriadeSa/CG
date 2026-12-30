#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>

// Heightmap terrain. 1 unit = 1 metre, centred on the origin, Y up.
class Terrain {
public:
    // Reads <folder>/heightmap.png (16-bit gray) and <folder>/terrain.txt
    bool load(const std::string& folder);

    // Ground height at (x, z), bilinear interpolation between 4 samples
    float height(float x, float z) const;

    std::vector<glm::vec3> vertices() const;
    std::vector<unsigned int> indices() const; // two triangles per cell

    int columns() const { return width; }
    int lines() const { return rows; }
    float cellSize() const { return spacing; }
    float sizeX() const { return (width - 1) * spacing; }
    float sizeZ() const { return (rows - 1) * spacing; }
    float minHeight() const { return low; }
    float maxHeight() const { return high; }

private:
    int width = 0, rows = 0;
    float spacing = 1.0f, low = 0.0f, high = 0.0f;
    std::vector<float> heights; // row by row
};