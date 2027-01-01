#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Camaras: 1 livre, 2 primeira pessoa, 3 terceira pessoa

enum class CameraMode { Free, FirstPerson, ThirdPerson };

struct Camera {
    CameraMode mode = CameraMode::Free;
    glm::vec3 position{0.0f, 15.0f, 45.0f};
    glm::vec2 heading{0.0f, -1.0f}; // direcao da camara livre no plano (x, z)
    glm::vec2 look{0.0f, 0.0f}; // para onde a cabeca olha (primeira pessoa)
    float zoom = 0.577f; // metade da altura da imagem a 1 m

    glm::vec3 front() const;
    void move(float forward, float distance);
    void turn(float amount);
    void lookAround(float dx, float dy);
    void nextMode();

    glm::mat4 view(const glm::vec3& bikePos, const glm::vec3& bikeDir, float bob) const;
    glm::mat4 projection(float aspect) const;
};