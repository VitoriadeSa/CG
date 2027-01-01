#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>

// Carregamento, consulta de altura e dimensões da grelha do terreno
class Terrain {
public:
    // Carrega <folder>/heightmap.png (16 bits em escala de cinza) e <folder>/terrain.txt
    bool load(const std::string& folder);

    // Devolve a altura do solo em (x, z) interpolada sobre a triangulação da grelha
    float height(float x, float z) const;

	// Gera buffers de vértices 3D e índices (dois triângulos por célula)
    std::vector<glm::vec3> vertices() const;
    std::vector<unsigned int> indices() const; // two triangles per cell

	// Dimensões e limites físicos do terreno (centrado na origem)
    int columns() const { return width; }
    int lines() const { return rows; }
    float cellSize() const { return spacing; }
	// Largura total ao longo de X e Z calculada pelo número de intervalos entre amostras
    float sizeX() const { return (width - 1) * spacing; }
    float sizeZ() const { return (rows - 1) * spacing; }
    float minHeight() const { return low; }
    float maxHeight() const { return high; }

private:
	// Resolução da grelha, espaçamento em metros e intervalo de cotas (linha a linha)
    int width = 0, rows = 0;
    float spacing = 1.0f, low = 0.0f, high = 0.0f;
    std::vector<float> heights; // linha a linha
};