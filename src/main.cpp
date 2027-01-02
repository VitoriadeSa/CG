#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/type_ptr.hpp>

#include "bike/Cyclist.h"
#include "camera/Camera.h"
#include "input/Input.h"
#include "render/Environment.h"
#include "render/Shader.h"
#include "terrain/Compute.h"
#include "terrain/Terrain.h"
#include "terrain/Textures.h"
#include "trail/Trail.h"
#include "trees/Trees.h" // tem de vir depois do Cyclist.h

int main() {
    // Janela e OpenGL
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(1024, 768, "BikeTrail", nullptr, nullptr);
    if (!window) {
        std::cerr << "Nao foi possivel criar o contexto OpenGL\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return -1;
    std::cout << "OpenGL " << glGetString(GL_VERSION) << " em " << glGetString(GL_RENDERER) << "\n";
    glEnable(GL_DEPTH_TEST);

    // Shaders
    GLuint program = makeProgram("shaders/basic.vert", "shaders/basic.frag");
    GLuint ground = makeProgram("shaders/terrain.vert", "shaders/terrain.frag");
    GLuint sky = makeProgram("shaders/sky.vert", "shaders/sky.frag");
    GLuint rider = makeProgram("shaders/cyclist.vert", "shaders/cyclist.frag");
    GLuint trailCS = linkProgram({compileShader(GL_COMPUTE_SHADER, "shaders/trail.comp")});
    GLuint normalsCS = linkProgram({compileShader(GL_COMPUTE_SHADER, "shaders/normals.comp")});
    if (!program || !ground || !sky || !rider || !trailCS || !normalsCS) return -1;
    GLint mvpLoc = glGetUniformLocation(program, "uMVP");
    GLint colorLoc = glGetUniformLocation(program, "uColor");

    // Terreno e trilha
    Terrain terrain;
    if (!terrain.load("data")) return -1;
    std::vector<glm::vec3> vertices = terrain.vertices();
    std::vector<unsigned int> indices = terrain.indices();
    GLuint terrainVAO = makeVAO(vertices);
    GLuint ebo;
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    Trail trail(terrain, "data/trail.txt");
    if (!trail.valid()) return -1;

    // Texturas do terreno (unidades 0 a 4)
    GLuint textures[5] = {
        noiseTexture({0.22f, 0.40f, 0.14f}), // relva
        noiseTexture({0.72f, 0.50f, 0.28f}), // terra
        noiseTexture({0.50f, 0.48f, 0.45f}), // rocha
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

    // Céus: dia, pôr do sol, noite e nascer do sol
    Environment environment;
    environment.init();
    GLuint emptyVAO;
    glGenVertexArrays(1, &emptyVAO);

    // Ciclista (unidade 6)
    glActiveTexture(GL_TEXTURE6);
    Cyclist cyclist;
    if (!cyclist.load("data/models")) return -1;
    // A textura é um atlas: limitar os mipmaps evita misturar cores
    glBindTexture(GL_TEXTURE_2D, cyclist.texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 2);
    glUseProgram(rider);
    glUniform1i(glGetUniformLocation(rider, "uTex"), 6);

    // Árvores (unidade 7)
    Trees trees;
    if (!trees.load(terrain, trail.sample(1000))) return -1;

    // Marcadores: pontos da curva, seta amarela e lâmpada
    GLuint knotVAO = makeVAO(trail.controlPoints());
    GLuint bulbVAO = makeVAO({glm::vec3(0.0f)});
    glPointSize(10.0f);
    // Seta a apontar para baixo, feita de dois planos cruzados
    std::vector<glm::vec3> arrow;
    for (glm::vec3 side : {glm::vec3(1, 0, 0), glm::vec3(0, 0, 1)}) {
        glm::vec3 up(0, 1, 0), s = side * 0.5f, n = side * 0.15f;
        arrow.insert(arrow.end(), {glm::vec3(0), up + s, up - s,
                                   up - n, up + n, up * 2.0f + n,
                                   up - n, up * 2.0f + n, up * 2.0f - n});
    }
    GLuint arrowVAO = makeVAO(arrow);

    // Estado inicial
    Camera camera;
    camera.position = {0.0f, terrain.maxHeight() + 400.0f, terrain.sizeZ() * 0.6f};
    float speed = 0.0f, phase = 0.0f; // m/s e volta do pedal (0 a 1)
    bool riding = false;
    std::string title;
    float last = static_cast<float>(glfwGetTime());
    printControls();

    while (!glfwWindowShouldClose(window)) {
        float now = static_cast<float>(glfwGetTime());
        float deltaTime = now - last; // segundos desde a última imagem
        last = now;

        // Comandos
        BikeInput input = processInput(window, camera, deltaTime);
        environment.readKeys(window);
        if (input.start) {
            if (trail.finished()) trail.restart();
            if (!trail.offTrail()) riding = true;
        }

        // Movimento da bicicleta
        // Fora da pista pode voltar com A/D mesmo parada
        float grip = trail.offTrail() ? 1.0f : glm::min(speed / 3.0f, 1.0f);
        trail.steer(input.steer * 4.0f * deltaTime * grip);

        // Gravidade: tangent().y é a inclinação (positiva a subir)
        float gravity = glm::clamp(1.0f - 5.0f * trail.tangent().y, 0.4f, 2.0f);
        float effort = input.sprint ? 8.3f : 5.0f; // 30 ou 18 km/h no plano
        float target = riding && !input.brake ? glm::min(effort * gravity, 12.5f) : 0.0f;

        // A velocidade aproxima-se do alvo aos poucos (travar é mais rápido)
        speed += (target - speed) * glm::min((input.brake ? 3.0f : 1.0f) * deltaTime, 1.0f);
        if (input.brake && speed < 0.3f) {
            speed = 0.0f;
            riding = false;
        }
        trail.advance(speed, deltaTime);

        // Sair da pista ou chegar ao fim: parar na hora
        if (trail.offTrail() || trail.finished()) {
            riding = false;
            speed = 0.0f;
        }

        // Avisos na janela e na consola
        std::string text = "BikeTrail";
        if (trail.finished()) text += " - CHEGADA! (Espaco para recomecar)";
        else if (trail.offTrail()) text += " - FORA DA PISTA!";
        if (text != title) {
            glfwSetWindowTitle(window, text.c_str());
            std::cout << text << "\n";
            title = text;
        }

        // Pedalada e bobbing
        phase = glm::fract(phase + speed * deltaTime / 5.0f); // 1 volta por 5 m
        // Duas parábolas imitam a onda sinusoidal, entre -1 e 1
        float wave = phase < 0.5f ? 16.0f * phase * (0.5f - phase)
                                  : -16.0f * (phase - 0.5f) * (1.0f - phase);

        // Desenho
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) { glfwWaitEvents(); continue; }
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::vec3 bikePos = trail.position();
        glm::vec3 bikeDir = trail.tangent();
        glm::mat4 proj = camera.projection(float(width) / height);
        // A câmara aponta para P(t + Δt); 0.18 é a força do bobbing
        glm::mat4 view = camera.view(bikePos, trail.lookDirection(), 0.18f * wave); // Bobbing
        glm::mat4 viewProj = proj * view;
        glm::mat4 cameraWorld = glm::inverse(view); // posição e eixos da câmara

        // Matriz da ciclista: o +Z do modelo segue a tangente; lift põe as rodas no chão
        glm::mat4 model = glm::inverse(glm::lookAt(bikePos, bikePos - bikeDir, glm::vec3(0, 1, 0)));
        model = glm::translate(model, glm::vec3(0, cyclist.lift, 0));

        // Lanterna no capacete: (0, 0.9, 0.09) é a testa, nas coordenadas do modelo
        glm::vec3 lampPos = glm::vec3(model * glm::vec4(0.0f, 0.9f, 0.09f, 1.0f));
        glm::vec3 lampDir = glm::normalize(bikeDir - glm::vec3(0, 0.18f, 0));
        // Na primeira pessoa segue o olhar
        if (camera.mode == CameraMode::FirstPerson) {
            lampPos = glm::vec3(cameraWorld[3]);
            lampDir = -glm::vec3(cameraWorld[2]);
        }
        environment.apply(ground, lampPos, lampDir);
        environment.apply(rider, lampPos, lampDir);
        environment.apply(trees.program, lampPos, lampDir);

        // Céu: primeiro, sem a posição da câmara
        glm::mat4 inv = glm::inverse(proj * glm::mat4(glm::mat3(view)));
        glDisable(GL_DEPTH_TEST);
        glUseProgram(sky);
        glUniform1i(glGetUniformLocation(sky, "uSky"), Environment::unit(environment.mode));
        glUniformMatrix4fv(glGetUniformLocation(sky, "uInv"), 1, GL_FALSE, glm::value_ptr(inv));
        glBindVertexArray(emptyVAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_DEPTH_TEST);

        // Terreno
        glUseProgram(ground);
        glUniformMatrix4fv(glGetUniformLocation(ground, "uMVP"), 1, GL_FALSE, glm::value_ptr(viewProj));
        glBindVertexArray(terrainVAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr);

        // Árvores: só na primeira e na terceira pessoa
        if (camera.mode != CameraMode::Free)
            trees.render(viewProj, glm::vec3(cameraWorld[3]), camera.zoom);

        // Pontos de controlo da curva
        glUseProgram(program);
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(viewProj));
        glUniform3f(colorLoc, 1.0f, 0.85f, 0.2f);
        glBindVertexArray(knotVAO);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(trail.controlPoints().size()));

        // Ciclista (não se desenha na primeira pessoa)
        if (camera.mode != CameraMode::FirstPerson) {
            glm::mat4 mvp = viewProj * model;
            glUseProgram(rider);
            glUniformMatrix4fv(glGetUniformLocation(rider, "uMVP"), 1, GL_FALSE, glm::value_ptr(mvp));
            glUniformMatrix4fv(glGetUniformLocation(rider, "uModel"), 1, GL_FALSE, glm::value_ptr(model));
            // Avermelhada quando está fora da pista
            glm::vec3 tint = trail.offTrail() ? glm::vec3(1.0f, 0.3f, 0.3f) : glm::vec3(1.0f);
            glUniform3fv(glGetUniformLocation(rider, "uTint"), 1, glm::value_ptr(tint));
            cyclist.animate(phase);
            cyclist.draw();

            // À noite, um ponto amarelo mostra a lâmpada no capacete
            if (environment.mode == 2) {
                glm::mat4 bulb = viewProj * glm::translate(glm::mat4(1.0f), lampPos);
                glUseProgram(program);
                glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(bulb));
                glUniform3f(colorLoc, 1.0f, 1.0f, 0.7f);
                glBindVertexArray(bulbVAO);
                glDrawArrays(GL_POINTS, 0, 1);
            }
        }

        // Seta amarela na câmara livre
        if (camera.mode == CameraMode::Free) {
            // Cresce com a distância, para se ver de longe
            float size = glm::max(glm::distance(camera.position, bikePos) * 0.03f, 1.0f);
            glm::mat4 arrowModel = glm::translate(glm::mat4(1.0f), bikePos + glm::vec3(0, 2.5f, 0));
            arrowModel = glm::scale(arrowModel, glm::vec3(size));
            glm::mat4 mvp = viewProj * arrowModel;
            glDisable(GL_DEPTH_TEST); // sempre visível, mesmo atrás dos montes
            glUseProgram(program);
            glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, glm::value_ptr(mvp));
            glUniform3f(colorLoc, 1.0f, 1.0f, 0.0f);
            glBindVertexArray(arrowVAO);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(arrow.size()));
            glEnable(GL_DEPTH_TEST);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}