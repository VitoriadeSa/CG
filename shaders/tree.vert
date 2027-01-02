#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;
layout (std430, binding = 0) readonly buffer Trees { vec4 trees[]; };
layout (std430, binding = 1) readonly buffer Visible { uint ids[]; };
uniform mat4 uViewProj;
out vec3 vNormal;
out vec3 vPos;
out vec2 vUV;

void main() {
    vec4 tree = trees[ids[gl_InstanceID]];
    // Rotação diferente em cada árvore, a partir de um vetor
    vec2 d = normalize(fract(tree.xz * vec2(0.137, 0.291)) - 0.5 + 0.001);
    mat3 rotation = mat3(d.x, 0.0, d.y, 0.0, 1.0, 0.0, -d.y, 0.0, d.x);

    vPos = tree.xyz + rotation * aPos * tree.w;
    vNormal = rotation * aNormal;
    vUV = aUV;
    gl_Position = uViewProj * vec4(vPos, 1.0);
}