#version 410 core

// Combina textura 2D, matiz (uTint) e iluminação direcional aproximada.

// Normal interpolada do vértice (em espaço de mundo/modelo, conforme o vertex shader)
in vec3 vNormal;
// Coordenadas de textura UV interpoladas
in vec2 vUV;
// Textura 2D vinculada a partir do C++
uniform sampler2D uTex;
// Multiplicador de cor (tint) para ajustar o tom final da superfície
uniform vec3 uTint;
// Cor final escrita no framebuffer
out vec4 FragColor;

void main() {
	// Direção fixa do sol (mesma convenção usada no skybox para coerência visual)
    const vec3 sun = normalize(vec3(0.6, 0.35, 0.4));
	// Iluminação aproximada: base de 0.5 + contribuição difusa até 0.6 (normal re-normalizada após interpolação)
    float light = 0.5 + 0.6 * max(dot(normalize(vNormal), sun), 0.0);
	// Aplica textura, fator de luz e matiz; nota que light pode chegar a 1.1 (ligeira sobre-exposição ao sol)
    FragColor = vec4(texture(uTex, vUV).rgb * light * uTint, 1.0);
}