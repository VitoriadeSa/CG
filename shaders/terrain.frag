#version 410 core
in vec3 vPos;
in vec2 vUV;
uniform sampler2D uGrass, uDirt, uRock, uTrail, uNormals;
uniform float uMin, uMax;
uniform vec3 uSunColor, uAmbient, uLampPos, uLampDir;
uniform bool uLampOn;
out vec4 FragColor;

// Lanterna: um cone de luz que enfraquece com a distância
vec3 lamp(vec3 n) {
    if (!uLampOn) return vec3(0.0);
    vec3 v = vPos - uLampPos;
    float d = length(v);
    vec3 l = v / d;
    float cone = smoothstep(0.80, 0.93, dot(l, uLampDir)); // dot compara direções
    float fade = 1.0 / (1.0 + 0.04 * d + 0.004 * d * d);
    return vec3(1.0, 0.95, 0.8) * 4.0 * cone * fade * (0.35 + 0.65 * max(dot(n, -l), 0.0));
}

void main() {
    // Normal (xyz) e sombra (a) calculadas no normals.comp
    vec2 size = vec2(textureSize(uNormals, 0));
    vec4 data = texture(uNormals, (vUV * (size - 1.0) + 0.5) / size);
    vec3 n = normalize(data.xyz);
    const vec3 sun = normalize(vec3(0.6, 0.35, 0.4));
    float h = clamp((vPos.y - uMin) / max(uMax - uMin, 1.0), 0.0, 1.0);

    // Relva com variação de escala e manchas secas
    vec2 tile = vPos.xz / 10.0;
    float big = texture(uGrass, vPos.xz / 170.0).g / 0.40;
    float dry = texture(uGrass, vPos.zx / 610.0).g / 0.40;
    vec3 grass = texture(uGrass, tile).rgb * big;
    grass = mix(grass, vec3(0.45, 0.42, 0.18), smoothstep(1.0, 1.2, dry) * 0.6);
    float rockAmount = max(1.0 - smoothstep(0.75, 0.90, n.y), smoothstep(0.75, 1.0, h));
    vec3 color = mix(grass, texture(uRock, tile).rgb, rockAmount);

    // Trilha: terra com pedras e borda irregular
    vec3 dirt = texture(uDirt, tile).rgb;
    float stone = smoothstep(0.55, 0.60, texture(uRock, vPos.xz / 3.0).r);
    dirt = mix(dirt, texture(uRock, tile).rgb, stone * 0.6);
    float edge = texture(uDirt, vPos.xz / 23.0).r / 0.72 - 1.0;
    color = mix(color, dirt, smoothstep(0.3, 0.7, texture(uTrail, vUV).r + edge * 0.5));

    vec3 direct = uSunColor * max(dot(n, sun), 0.0) * data.a;
    FragColor = vec4(color * (uAmbient + direct + lamp(n)), 1.0);
}