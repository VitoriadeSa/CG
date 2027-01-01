#version 410 core

// Pinta cada fragmento com uma cor uniforme opaca, sem iluminação ou texturas

// Cor RGB enviada pelo lado da CPU (C++) a cada chamada de desenho
uniform vec3 uColor;
// Cor final escrita no framebuffer para o píxel/fragmento atual
out vec4 FragColor;

void main() {
	// Promove a cor RGB para RGBA com alfa 1.0 (totalmente opaco)
    FragColor = vec4(uColor, 1.0);
}
