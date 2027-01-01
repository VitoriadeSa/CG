#version 410 core

// Amostra o cubemap do céu na direção da câmara/cubo e escreve a cor final

// Direção 3D interpolada a partir do vertex shader (em regra, posição local do cubo)
in vec3 vDir;
// Textura cubemap do céu (gerada proceduralmente, p. ex., por makeSkyCube)
uniform samplerCube uSky;
// Cor final escrita no framebuffer para o fragmento atual
out vec4 FragColor;

void main() {
	// Lê diretamente a cor do cubemap na direção vDir (sem alfa extra, mantendo o canal do sampler)
    FragColor = texture(uSky, vDir);
}