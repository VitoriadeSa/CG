#version 430 core
in vec3 vNormal;
in vec2 vUV;
uniform sampler2D uTex;
uniform bool uFar;
out vec4 FragColor;

void main() {
    vec3 color = vec3(0.12, 0.23, 0.08); // árvore distante: verde liso
    if (!uFar) {
        vec4 texel = texture(uTex, vUV);
        if (texel.a < 0.5) discard; // recorta o fundo das folhas
        color = texel.rgb;
    }
    const vec3 sun = normalize(vec3(0.6, 0.35, 0.4));
    // abs: as folhas são iluminadas dos dois lados
    float light = 0.55 + 0.5 * abs(dot(normalize(vNormal), sun));
    FragColor = vec4(color * light, 1.0);
}