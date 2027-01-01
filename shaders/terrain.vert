#version 410 core

// Propaga coordenadas de mundo, calcula UVs globais do terreno e projeta o VBO

// Posição 3D do vértice da grelha (em metros, centrada na origem, Y para cima)
layout (location = 0) in vec3 aPos;
// Matriz combinada Model * View * Projection enviada pela CPU (C++)
uniform mat4 uMVP;
// Dimensões físicas totais do terreno ao longo de X e Z (em metros)
uniform vec2 uSize; 

// Saídas interpoladas para o fragment shader do terreno
out vec3 vPos;
out vec2 vUV;

void main() {
	// Guarda a posição em espaço de mundo para amostragem de tiles e cálculo de altitude
    vPos = aPos;
	// Converte coordenadas centradas em [-uSize/2, +uSize/2] para o intervalo [0, 1] da máscara/normais
    vUV = aPos.xz / uSize + 0.5;
	// Projeta a posição homogénea para coordenadas de recorte (clip space)
    gl_Position = uMVP * vec4(aPos, 1.0);
}
