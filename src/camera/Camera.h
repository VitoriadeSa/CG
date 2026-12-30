#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum class CameraMode { Free, FirstPerson, ThirdPerson };

struct Camera {
    CameraMode mode = CameraMode::Free;
    glm::vec3 position{0.0f, 15.0f, 45.0f};
    float yaw = -90.0f;   // degrees, -90 looks towards -Z
    float pitch = -18.0f; // degrees
    float fov = 60.0f;    // zoom: smaller angle = closer

    // Direction the free camera is looking at
    glm::vec3 front() const;
    void move(float forward, float right, float up, float distance);
    void turn(float deltaYaw, float deltaPitch);
    void nextMode();

    // bikePos and bikeDir (unit tangent) are only used by the trail modes
    glm::mat4 view(const glm::vec3& bikePos, const glm::vec3& bikeDir) const;
};
