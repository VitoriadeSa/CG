#version 410 core

// Combina normais/sombras GPU, mistura de materiais (relva/rocha/terra) e luz.

// Coordenadas de mundo e UV interpoladas a partir do vertex shader do terreno
in vec3 vPos;
in vec2 vUV;

// Texturas de superfície, máscara do trilho e mapa de normais + sombra (RGBA16F)
uniform sampler2D uGrass, uDirt, uRock, uTrail, uNormals;

// Limites altimétricos do terreno (em metros) para normalizar a cota
uniform float uMin;
uniform float uMax;

// Cor final escrita no framebuffer
out vec4 FragColor;

void main() {
    // Amostragem centrada nos texéis de uNormals para evitar desalinhamento nas bordas
    vec2 size = vec2(textureSize(uNormals, 0));
    vec4 data = texture(uNormals, (vUV * (size - 1.0) + 0.5) / size);
    vec3 n = normalize(data.xyz);

	// Iluminação: céu azulado ambiente + sol quente direto multiplicado pela oclusão em alpha
    const vec3 sun = normalize(vec3(0.6, 0.35, 0.4));
    vec3 ambient = vec3(0.35, 0.40, 0.50); // bluish light from the sky
    vec3 direct = vec3(1.00, 0.90, 0.70) * max(dot(n, sun), 0.0) * data.a;
	
	// Altura normalizada em [0, 1] (protege contra divisão por zero se uMax <= uMin)
    float h = clamp((vPos.y - uMin) / max(uMax - uMin, 1.0), 0.0, 1.0);

	// Repetição das texturas de solo a cada 10 metros no plano XZ
    vec2 tile = vPos.xz / 10.0;
	// Rocha entra por inclinação acentuada (n.y baixo) ou por altitude elevada (h perto de 1)
    float rockAmount = max(1.0 - smoothstep(0.75, 0.90, n.y), smoothstep(0.75, 1.0, h));
    vec3 color = mix(texture(uGrass, tile).rgb, texture(uRock, tile).rgb, rockAmount);
	
	// Sobrepõe a terra batida do trilho usando a máscara em uTrail (canal vermelho)
    color = mix(color, texture(uDirt, tile).rgb, texture(uTrail, vUV).r);

	// Aplica o balanço luminoso final ao material composto
    FragColor = vec4(color * (ambient + direct), 1.0);
}