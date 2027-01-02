#version 430 core
in vec3 vNormal;
in vec3 vPos;
in vec2 vUV;
uniform sampler2D uTex;
uniform bool uFar, uLampOn;
uniform vec3 uSunColor, uAmbient, uLampPos, uLampDir;
out vec4 FragColor;

void main() {
    vec3 color = vec3(0.12, 0.23, 0.08); // árvore distante
    if (!uFar) {
        vec4 texel = texture(uTex, vUV);
        if (texel.a < 0.5) discard; // recorta o fundo das folhas
        color = texel.rgb;
    }
    const vec3 sun = normalize(vec3(0.6, 0.35, 0.4));
    vec3 light = uAmbient * 1.4 + uSunColor * 0.5 * abs(dot(normalize(vNormal), sun));

    // Lanterna (as folhas recebem luz dos dois lados)
    if (uLampOn) {
        vec3 v = vPos - uLampPos;
        float d = length(v);
        float cone = smoothstep(0.80, 0.93, dot(v / d, uLampDir));
        light += vec3(1.0, 0.95, 0.8) * 3.0 * cone / (1.0 + 0.04 * d + 0.004 * d * d);
    }
    FragColor = vec4(color * light, 1.0);
}