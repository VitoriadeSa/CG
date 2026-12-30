#version 410 core
layout (location = 0) in vec3 aPos;
uniform mat4 uMVP;
uniform vec2 uSize; // terrain size in metres (x, z)
out vec3 vPos;
out vec2 vUV;
void main() {
    vPos = aPos;
    vUV = aPos.xz / uSize + 0.5;
    gl_Position = uMVP * vec4(aPos, 1.0);
}
