#pragma once

#include <glm/glm.hpp>
#include "utils/scenedata.h"

class Camera {
public:
    Camera() = default;
    Camera(const SceneCameraData &data, int width, int height);

    glm::mat4 getViewMatrix() const;
    glm::mat4 getInverseViewMatrix() const;
    glm::vec4 getPosition() const;
    float getAspectRatio() const;
    float getHeightAngle() const;
    float getFocalLength() const;
    float getAperture() const;

private:
    glm::mat4 m_view{1.f};
    glm::mat4 m_inverseView{1.f};
    glm::vec4 m_position{0.f, 0.f, 0.f, 1.f};
    float m_aspectRatio = 1.f;
    float m_heightAngle = 0.f;
    float m_focalLength = 0.f;
    float m_aperture = 0.f;
};
