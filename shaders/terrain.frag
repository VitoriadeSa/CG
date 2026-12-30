#version 410 core
in vec3 vPos;
in vec2 vUV;
uniform sampler2D uGrass, uDirt, uRock, uTrail, uNormals;
uniform float uMin;
uniform float uMax;
out vec4 FragColor;

void main() {
    // Normal (xyz) and shadow (a) computed by normals.comp
    vec2 size = vec2(textureSize(uNormals, 0));
    vec4 data = texture(uNormals, (vUV * (size - 1.0) + 0.5) / size);
    vec3 n = normalize(data.xyz);

    const vec3 sun = normalize(vec3(0.6, 0.35, 0.4));
    vec3 ambient = vec3(0.35, 0.40, 0.50); // bluish light from the sky
    vec3 direct = vec3(1.00, 0.90, 0.70) * max(dot(n, sun), 0.0) * data.a;
    float h = clamp((vPos.y - uMin) / max(uMax - uMin, 1.0), 0.0, 1.0);

    vec2 tile = vPos.xz / 10.0;
    float rockAmount = max(1.0 - smoothstep(0.75, 0.90, n.y), smoothstep(0.75, 1.0, h));
    vec3 color = mix(texture(uGrass, tile).rgb, texture(uRock, tile).rgb, rockAmount);
    color = mix(color, texture(uDirt, tile).rgb, texture(uTrail, vUV).r);

    FragColor = vec4(color * (ambient + direct), 1.0);
}