#pragma once

#include <glm/glm.hpp>
#include "utils/scenedata.h"

struct SceneObject;

struct SurfaceHit {
    float t = 0.f;
    glm::vec3 normal{0.f};
    glm::vec3 objectNormal{0.f};
    const SceneMaterial *material = nullptr;
    const SceneObject *object = nullptr;
};
