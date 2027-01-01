#version 410 core

// Projeta vértices 3D diretamente para clip space usando uma matriz MVP

// Posição 3D do vértice vinda do VBO (atributo 0)
layout (location = 0) in vec3 aPos;
// Matriz combinada Model * View * Projection enviada pela CPU (C++)
uniform mat4 uMVP;

void main() {
	// Transforma a posição homogénea (w = 1.0) para coordenadas de recorte (clip space)
    gl_Position = uMVP * vec4(aPos, 1.0);
}
