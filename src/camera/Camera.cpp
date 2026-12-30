#include "Camera.h"

static const glm::vec3 UP(0.0f, 1.0f, 0.0f);

glm::vec3 Camera::front() const {
    float y = glm::radians(yaw), p = glm::radians(pitch);
    return glm::vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p));
}

void Camera::move(float forward, float right, float up, float distance) {
    if (mode != CameraMode::Free) return;
    glm::vec3 side = glm::normalize(glm::cross(front(), UP));
    position += (front() * forward + side * right + UP * up) * distance;
}

void Camera::turn(float deltaYaw, float deltaPitch) {
    yaw += deltaYaw;
    // Limit the pitch: lookAt breaks when looking straight up or down
    pitch = glm::clamp(pitch + deltaPitch, -89.0f, 89.0f);
}

void Camera::nextMode() {
    mode = static_cast<CameraMode>((static_cast<int>(mode) + 1) % 3);
}

glm::mat4 Camera::view(const glm::vec3& bikePos, const glm::vec3& bikeDir) const {
    if (mode == CameraMode::FirstPerson) {
        glm::vec3 eye = bikePos + UP * 1.7f;
        return glm::lookAt(eye, eye + bikeDir, UP);
    }
    if (mode == CameraMode::ThirdPerson) {
        glm::vec3 eye = bikePos - bikeDir * 7.0f + UP * 3.5f;
        return glm::lookAt(eye, bikePos + UP * 1.0f, UP);
    }
    return glm::lookAt(position, position + front(), UP);
}
