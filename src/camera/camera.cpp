#include "camera.h"

Camera::Camera(const SceneCameraData &data, int width, int height) :
    m_position(glm::vec4(glm::vec3(data.pos), 1.f)),
    m_aspectRatio(static_cast<float>(width) / static_cast<float>(height)),
    m_heightAngle(data.heightAngle),
    m_focalLength(data.focalLength),
    m_aperture(data.aperture)
{
    glm::vec3 pos = glm::vec3(data.pos);
    glm::vec3 w = -glm::normalize(glm::vec3(data.look));
    glm::vec3 up = glm::vec3(data.up);
    glm::vec3 v = glm::normalize(up - glm::dot(up, w) * w);
    glm::vec3 u = glm::cross(v, w);

    glm::mat4 rotation(1.f);
    rotation[0] = glm::vec4(u.x, v.x, w.x, 0.f);
    rotation[1] = glm::vec4(u.y, v.y, w.y, 0.f);
    rotation[2] = glm::vec4(u.z, v.z, w.z, 0.f);

    glm::mat4 translation(1.f);
    translation[3] = glm::vec4(-pos, 1.f);

    m_view = rotation * translation;
    m_inverseView = glm::inverse(m_view);
}

glm::mat4 Camera::getViewMatrix() const {
    return m_view;
}

glm::mat4 Camera::getInverseViewMatrix() const {
    return m_inverseView;
}

glm::vec4 Camera::getPosition() const {
    return m_position;
}

float Camera::getAspectRatio() const {
    return m_aspectRatio;
}

float Camera::getHeightAngle() const {
    return m_heightAngle;
}

float Camera::getFocalLength() const {
    return m_focalLength;
}

float Camera::getAperture() const {
    return m_aperture;
}
