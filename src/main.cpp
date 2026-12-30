#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "camera/Camera.h"
#include "input/Input.h"
#include "terrain/Compute.h"
#include "terrain/Skybox.h"
#include "terrain/Terrain.h"
#include "terrain/Textures.h"
#include "trail/Trail.h"

static GLuint compileShader(GLenum type, const char* path) {
    std::ifstream file(path);
    if (!file) std::cerr << "Cannot open " << path << " (run from BikeTrail/)\n";
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string code = buffer.str();
    const char* src = code.c_str();

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << path << ":\n" << log << "\n";
    }
    return shader;
}

static GLuint linkProgram(const std::vector<GLuint>& shaders) {
    GLuint program = glCreateProgram();
    for (GLuint shader : shaders) glAttachShader(program, shader);
    glLinkProgram(program);
    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    return linked ? program : 0;
}

static GLuint makeProgram(const char* vert, const char* frag) {
    return linkProgram({compileShader(GL_VERTEX_SHADER, vert), compileShader(GL_FRAGMENT_SHADER, frag)});
}

static GLuint makeVAO(const std::vector<glm::vec3>& vertices) {
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    glEnableVertexAttribArray(0);
    return vao;
}

int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); // compute shaders
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1024, 768, "BikeTrail", nullptr, nullptr);
    if (!window) {
        std::cerr << "Could not create an OpenGL 4.3 context\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return -1;
    std::cout << "OpenGL " << glGetString(GL_VERSION) << " on " << glGetString(GL_RENDERER) << "\n";
    glEnable(GL_DEPTH_TEST);

    GLuint program = makeProgram("shaders/basic.vert", "shaders/basic.frag");
    GLuint ground = makeProgram("shaders/terrain.vert", "shaders/terrain.frag");
    GLuint sky = makeProgram("shaders/sky.vert", "shaders/sky.frag");
    GLuint trailCS = linkProgram({compileShader(GL_COMPUTE_SHADER, "shaders/trail.comp")});
    GLuint normalsCS = linkProgram({compileShader(GL_COMPUTE_SHADER, "shaders/normals.comp")});
    if (!program || !ground || !sky || !trailCS || !normalsCS) return -1;
    GLint mvpLoc = glGetUniformLocation(program, "uMVP");
    GLint colorLoc = glGetUniformLocation(program, "uColor");

    std::string folder = std::ifstream("data/terrain.txt") ? "data" : "data/test";
    Terrain terrain;
    if (!terrain.load(folder)) return -1;

    std::vector<glm::vec3> vertices = terrain.vertices();
    std::vector<unsigned int> indices = terrain.indices();
    GLuint terrainVAO = makeVAO(vertices);
    GLuint ebo;
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    Trail trail(terrain, "data/trail.txt");
    if (!trail.valid()) return -1;

    // Textures, one per unit: grass, dirt, rock, trail mask, normals
    GLuint textures[5] = {
        noiseTexture({0.22f, 0.40f, 0.14f}),
        noiseTexture({0.72f, 0.50f, 0.28f}),
        noiseTexture({0.50f, 0.48f, 0.45f}),
        computeTrail(trailCS, trail.sample(500), terrain.sizeX(), terrain.sizeZ()),
        computeNormals(normalsCS, vertices, terrain.columns(), terrain.lines(), terrain.cellSize())
    };
    const char* samplers[5] = {"uGrass", "uDirt", "uRock", "uTrail", "uNormals"};
    glUseProgram(ground);
    for (int i = 0; i < 5; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glUniform1i(glGetUniformLocation(ground, samplers[i]), i);
    }
    glUniform2f(glGetUniformLocation(ground, "uSize"), terrain.sizeX(), terrain.sizeZ());
    glUniform1f(glGetUniformLocation(ground, "uMin"), terrain.minHeight());
    glUniform1f(glGetUniformLocation(ground, "uMax"), terrain.maxHeight());

    // Skybox: cubemap on unit 5, drawn without any vertex buffer
    glActiveTexture(GL_TEXTURE5);
    makeSkyCube();
    glUseProgram(sky);
    glUniform1i(glGetUniformLocation(sky, "uSky"), 5);
    GLuint emptyVAO;
    glGenVertexArrays(1, &emptyVAO);

    // Marker for the bike: the 12 edges of a box standing on the ground
    std::vector<glm::vec3> box;
    glm::vec3 c[8];
    for (int i = 0; i < 8; ++i)
        c[i] = glm::vec3((i & 1) ? 0.4f : -0.4f, (i & 2) ? 1.2f : 0.0f, (i & 4) ? 0.4f : -0.4f);
    for (int i = 0; i < 8; ++i)
        for (int bit : {1, 2, 4})
            if (!(i & bit)) box.insert(box.end(), {c[i], c[i | bit]});

    GLuint boxVAO = makeVAO(box);
    GLuint knotVAO = makeVAO(trail.controlPoints());
    glPointSize(10.0f);

    Camera camera;
    camera.position = {0.0f, terrain.maxHeight() + 400.0f, terrain.sizeZ() * 0.6f};
    camera.pitch = -30.0f;
    float speed = 15.0f, phase = 0.0f;
    bool wasHit = false;
    float last = static_cast<float>(glfwGetTime());

    // 1, -1 or 0 depending on which of two keys is down
    auto axis = [&](int positive, int negative) {
        return float(glfwGetKey(window, positive) == GLFW_PRESS) -
               float(glfwGetKey(window, negative) == GLFW_PRESS);
    };

    while (!glfwWindowShouldClose(window)) {
        float now = static_cast<float>(glfwGetTime());
        float deltaTime = now - last;
        last = now;

        processInput(window, camera, deltaTime);

        // Riding controls and collision
        bool hit = false;
        if (camera.mode != CameraMode::Free) {
            speed = glm::clamp(speed + axis(GLFW_KEY_W, GLFW_KEY_S) * 10.0f * deltaTime, 0.0f, 40.0f);
            hit = trail.steer(axis(GLFW_KEY_D, GLFW_KEY_A) * 4.0f * deltaTime);
        }
        float actual = hit ? glm::min(speed, 5.0f) : speed;
        if (hit != wasHit)
            glfwSetWindowTitle(window, hit ? "BikeTrail - LIMITE DA TRILHA!" : "BikeTrail");
        wasHit = hit;
        trail.advance(actual, deltaTime);

        // Pedalling bob: sine wave, one cycle every 8 m
        phase = glm::fract(phase + actual * deltaTime / 8.0f);
        float wave = glm::sin(phase * 6.2831853f);

        glm::vec3 bikePos = trail.position();
        glm::vec3 bikeDir = trail.tangent();

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) { glfwWaitEvents(); continue; }
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 proj = glm::perspective(glm::radians(camera.fov), float(width) / height, 0.5f, 30000.0f);
        glm::mat4 view = camera.view(bikePos, bikeDir);
        if (camera.mode == CameraMode::FirstPerson)
            view = glm::translate(glm::mat4(1.0f), glm::vec3(0, -0.08f * wave, 0)) * view;
        glm::mat4 viewProj = proj * view;

        // Sky first, ignoring the camera position
        glm::mat4 inv = glm::inverse(proj * glm::mat4(glm::mat3(view)));
        glDisable(GL_DEPTH_TEST);
        glUseProgram(sky);
        glUniformMatrix4fv(glGetUniformLocation(sky, "uInv"), 1, GL_FALSE, glm::value_ptr(inv));
        glBindVertexArray(emptyVAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_DEPTH_TEST);

        glUseProgram(ground);
        glUniformMatrix4fv(glGetUniformLocation(ground, "uMVP"), 1, GL_FALSE, glm::value_ptr(viewProj));
        glBindVertexArray(terrainVAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr);

        glUseProgram(program);
        auto draw = [&](GLuint vao, GLenum mode, size_t count, const glm::mat4& model, const glm::vec3& color) {
            glm::mat4 mvp = viewProj * model;
            glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(mvp));
            glUniform3fv(colorLoc, 1, glm::value_ptr(color));
            glBindVertexArray(vao);
            glDrawArrays(mode, 0, static_cast<GLsizei>(count));
        };

        draw(knotVAO, GL_POINTS, trail.controlPoints().size(), glm::mat4(1.0f), {1.0f, 0.85f, 0.2f});

        if (camera.mode != CameraMode::FirstPerson) {
            glm::mat4 model = glm::inverse(glm::lookAt(bikePos, bikePos - bikeDir, glm::vec3(0, 1, 0)));
            glm::vec3 color = hit ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(1.0f, 0.8f, 0.1f);
            draw(boxVAO, GL_LINES, box.size(), model, color);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}