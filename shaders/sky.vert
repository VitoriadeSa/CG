#version 410 core
uniform mat4 uInv;
out vec3 vDir;
void main() {
    // One triangle that covers the whole screen
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0;
    vec4 d = uInv * vec4(p, 1.0, 1.0);
    vDir = d.xyz / d.w;
    gl_Position = vec4(p, 0.0, 1.0);
}