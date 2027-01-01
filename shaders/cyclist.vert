#version 410 core

// Transforma vértices para clip space e propaga normais e UVs ao fragment shader.

// Atributos de vértice vindos do VBO
layout (location = 0) in vec3 aPos; // Posição 3D local
layout (location = 1) in vec3 aNormal; // Normal 3D local
layout (location = 2) in vec2 aUV; // Coordenadas de textura (s, t)

// Matrizes de transformação enviadas pela CPU (C++)
uniform mat4 uMVP; // Projection * View * Model
uniform mat4 uModel; // Transformação do objeto no mundo

// Saídas interpoladas para o fragment shader
out vec3 vNormal;
out vec2 vUV;

void main() {
	// Aplica apenas rotação/escala uniforme de uModel (sem translação); se houver escala não uniforme, convém usar transpose(inverse(mat3(uModel)))
    vNormal = mat3(uModel) * aNormal;
	// Repassa as coordenadas UV sem alteração
    vUV = aUV;
	// Transforma a posição homogénea para coordenadas de recorte (clip space)
    gl_Position = uMVP * vec4(aPos, 1.0);
}