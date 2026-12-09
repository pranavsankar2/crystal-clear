#pragma once

#include <glm/glm.hpp>
#include "utils/scenedata.h"

constexpr float kEpsilon = 1e-4f;

struct Hit {
    float t;
    glm::vec3 normal;
};

namespace Intersect {
    bool sphere(const glm::vec3 &p, const glm::vec3 &d, Hit &hit);
    bool cube(const glm::vec3 &p, const glm::vec3 &d, Hit &hit);
    bool cylinder(const glm::vec3 &p, const glm::vec3 &d, Hit &hit);
    bool cone(const glm::vec3 &p, const glm::vec3 &d, Hit &hit);
    bool primitive(PrimitiveType type, const glm::vec3 &p, const glm::vec3 &d, Hit &hit);
}
