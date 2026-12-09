#include "lighting.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

float spotFalloff(const SceneLightData &light, const glm::vec3 &toPoint) {
    float inner = light.angle - light.penumbra;
    float theta = std::acos(std::clamp(glm::dot(glm::normalize(glm::vec3(light.dir)), toPoint), -1.f, 1.f));
    if (theta <= inner) {
        return 1.f;
    }
    if (theta > light.angle) {
        return 0.f;
    }
    float x = (theta - inner) / (light.angle - inner);
    return 1.f - (-2.f * x * x * x + 3.f * x * x);
}

}

namespace Lighting {

glm::vec3 reflect(const glm::vec3 &incident, const glm::vec3 &normal) {
    return incident - 2.f * glm::dot(incident, normal) * normal;
}

LightSample sample(const SceneLightData &light, const glm::vec3 &position) {
    if (light.type == LightType::LIGHT_DIRECTIONAL) {
        return {-glm::normalize(glm::vec3(light.dir)), std::numeric_limits<float>::infinity(), glm::vec3(light.color)};
    }
    glm::vec3 offset = glm::vec3(light.pos) - position;
    float distance = glm::length(offset);
    glm::vec3 toLight = offset / distance;
    float intensity = std::min(1.f, 1.f / (light.function.x + distance * (light.function.y + distance * light.function.z)));
    if (light.type == LightType::LIGHT_SPOT) {
        intensity *= spotFalloff(light, -toLight);
    }
    return {toLight, distance, intensity * glm::vec3(light.color)};
}

glm::vec3 shade(const SceneGlobalData &globals, const std::vector<SceneLightData> &lights,
                const SceneMaterial &material, const glm::vec3 &position, const glm::vec3 &normal,
                const glm::vec3 &toEye, const glm::vec3 &diffuse, const Visibility &visibility) {
    glm::vec3 color = globals.ka * glm::vec3(material.cAmbient);

    for (const SceneLightData &light : lights) {
        LightSample incoming = sample(light, position);
        float lambert = glm::dot(normal, incoming.toLight);
        if (incoming.radiance == glm::vec3(0.f) || lambert <= 0.f) {
            continue;
        }
        float visible = visibility(incoming.toLight, incoming.distance);
        if (visible <= 0.f) {
            continue;
        }
        float highlight = glm::dot(reflect(-incoming.toLight, normal), toEye);
        float specular = highlight > 0.f ? std::pow(highlight, material.shininess) : 0.f;
        color += visible * incoming.radiance * (diffuse * lambert + globals.ks * glm::vec3(material.cSpecular) * specular);
    }

    return color;
}

}
