#include "Camera.h"

static const glm::vec3 UP(0.0f, 1.0f, 0.0f);

// Câmara livre 

glm::vec3 Camera::front() const {
    // Olha em frente e um pouco para baixo
    return glm::normalize(glm::vec3(heading.x, -0.58f, heading.y));
}

void Camera::move(float forward, float distance) {
    if (mode != CameraMode::Free) return;
    // Anda sempre à mesma altura
    position += glm::vec3(heading.x, 0.0f, heading.y) * (forward * distance);
}

void Camera::turn(float amount) {
    if (mode != CameraMode::Free) return;
    // Rodar sem ângulos: soma um pouco do vetor perpendicular e normaliza
    heading = glm::normalize(heading + glm::vec2(-heading.y, heading.x) * amount);
}

// Cabeça na primeira pessoa 

void Camera::lookAround(float dx, float dy) {
    // Limites humanos aproximados: 80 graus para os lados, 60 para cima, 70 para baixo
    look.x = glm::clamp(look.x + dx, -0.85f, 0.85f);
    look.y = glm::clamp(look.y + dy, -0.73f, 0.63f);
}

void Camera::nextMode() {
    // Livre -> primeira pessoa -> terceira pessoa -> livre
    mode = static_cast<CameraMode>((static_cast<int>(mode) + 1) % 3);
}

// Matriz de vista (onde está a câmara e para onde olha) 

glm::mat4 Camera::view(const glm::vec3& bikePos, const glm::vec3& bikeDir, float bob) const {
    if (mode == CameraMode::FirstPerson) {
        // Olhos a 1,7 m, a subir e descer com a pedalada
        glm::vec3 eye = bikePos + UP * (1.7f + bob * 2.0f);
        glm::vec3 right = glm::normalize(glm::cross(bikeDir, UP));
        glm::vec3 up = glm::cross(right, bikeDir);
        // Mistura frente, lado e cima para obter a direção do olhar
        glm::vec3 dir = glm::normalize(bikeDir * (1.0f - glm::abs(look.x)) + right * look.x);
        dir = glm::normalize(dir * (1.0f - glm::abs(look.y)) + up * look.y);
        return glm::lookAt(eye, eye + dir, UP);
    }
    if (mode == CameraMode::ThirdPerson) {
        // Atrás e acima da ciclista
        glm::vec3 eye = bikePos - bikeDir * 7.0f + UP * 3.5f;
        return glm::lookAt(eye, bikePos + UP * 1.0f, UP);
    }
    return glm::lookAt(position, position + front(), UP);
}

// Matriz de projeção 

glm::mat4 Camera::projection(float aspect) const {
    // Perspetiva em todas as câmaras: retângulo no plano próximo (o zoom muda o seu tamanho)
    float h = 0.5f * zoom;
    return glm::frustum(-h * aspect, h * aspect, -h, h, 0.5f, 30000.0f);
}