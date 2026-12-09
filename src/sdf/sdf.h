#pragma once

#include <glm/glm.hpp>

namespace Sdf {
    float sphere(const glm::vec3 &p, float radius);
    float box(const glm::vec3 &p, const glm::vec3 &halfExtents);
    float roundBox(const glm::vec3 &p, const glm::vec3 &halfExtents, float radius);
    float cylinder(const glm::vec3 &p, float radius, float halfHeight);
    float cappedCone(const glm::vec3 &p, float halfHeight, float bottomRadius, float topRadius);
    float torus(const glm::vec3 &p, float majorRadius, float minorRadius);
    float capsule(const glm::vec3 &p, const glm::vec3 &a, const glm::vec3 &b, float radius);
    float hexPrism(const glm::vec3 &p, float apothem, float halfHeight);
    float plane(const glm::vec3 &p, const glm::vec3 &normal, float offset);
    float crystal(const glm::vec3 &p, float apothem, float halfHeight, float tipHeight);

    float unite(float a, float b);
    float subtract(float a, float b);
    float intersect(float a, float b);
    float smoothUnite(float a, float b, float k);
    float smoothSubtract(float a, float b, float k);

    glm::vec3 repeat(const glm::vec3 &p, const glm::vec3 &period);
    glm::vec3 repeatLimited(const glm::vec3 &p, float period, const glm::vec3 &limit);
    glm::vec3 rotateY(const glm::vec3 &p, float angle);
    glm::vec3 rotateZ(const glm::vec3 &p, float angle);
    glm::vec3 rotateX(const glm::vec3 &p, float angle);
}
