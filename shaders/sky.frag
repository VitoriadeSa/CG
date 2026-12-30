#version 410 core
in vec3 vDir;
uniform samplerCube uSky;
out vec4 FragColor;
void main() {
    FragColor = texture(uSky, vDir);
}