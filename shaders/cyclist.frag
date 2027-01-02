#version 410 core
in vec3 vNormal;
in vec2 vUV;
uniform sampler2D uTex;
uniform vec3 uTint, uSunColor, uAmbient;
out vec4 FragColor;
void main() {
    const vec3 sun = normalize(vec3(0.6, 0.35, 0.4));
    // Um pouco mais de luz ambiente, para a ciclista se ver à noite
    vec3 light = uAmbient * 1.5 + uSunColor * 0.6 * max(dot(normalize(vNormal), sun), 0.0);
    FragColor = vec4(texture(uTex, vUV).rgb * light * uTint, 1.0);
}