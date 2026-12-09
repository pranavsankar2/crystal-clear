#pragma once

#include <functional>
#include <vector>
#include <glm/glm.hpp>
#include "utils/scenedata.h"

namespace Lighting {
    using Visibility = std::function<float(const glm::vec3 &toLight, float distance)>;

    struct LightSample {
        glm::vec3 toLight;
        float distance;
        glm::vec3 radiance;
    };

    glm::vec3 reflect(const glm::vec3 &incident, const glm::vec3 &normal);
    LightSample sample(const SceneLightData &light, const glm::vec3 &position);
    glm::vec3 shade(const SceneGlobalData &globals, const std::vector<SceneLightData> &lights,
                    const SceneMaterial &material, const glm::vec3 &position, const glm::vec3 &normal,
                    const glm::vec3 &toEye, const glm::vec3 &diffuse, const Visibility &visibility);
}
