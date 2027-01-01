#version 410 core

// Gera geometria procedural sem buffers e calcula direções para o cubemap

// Matriz inversa (p. ex., inverse(projection * view_rotation)) enviada pela CPU
uniform mat4 uInv;
// Direção 3D interpolada para o fragment shader amostrar o cubemap
out vec3 vDir;

void main() {
    // Gera 3 vértices (-1,-1), (3,-1) e (-1,3) que cobrem o viewport inteiro sem costuras
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0;
	// Desprojeta o ponto do plano distante (z = 1.0) de clip space para espaço de mundo/câmara
    vec4 d = uInv * vec4(p, 1.0, 1.0);
	// Divisão perspetiva para obter a direção 3D real
    vDir = d.xyz / d.w;
	// Coloca z = 0.0 no plano de recorte (ou no limite de profundidade conforme o estado do depth test)
    gl_Position = vec4(p, 0.0, 1.0);
}