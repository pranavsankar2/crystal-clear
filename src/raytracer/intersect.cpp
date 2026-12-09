#include "intersect.h"
#include <cmath>
#include <limits>

namespace {

constexpr float kRadius = 0.5f;
constexpr float kHalfHeight = 0.5f;

bool consider(float t, const glm::vec3 &normal, Hit &hit) {
    if (t > kEpsilon && t < hit.t) {
        hit.t = t;
        hit.normal = normal;
        return true;
    }
    return false;
}

int solveQuadratic(float a, float b, float c, float roots[2]) {
    if (std::abs(a) < 1e-8f) {
        if (std::abs(b) < 1e-8f) {
            return 0;
        }
        roots[0] = -c / b;
        return 1;
    }
    float discriminant = b * b - 4.f * a * c;
    if (discriminant < 0.f) {
        return 0;
    }
    float root = std::sqrt(discriminant);
    roots[0] = (-b - root) / (2.f * a);
    roots[1] = (-b + root) / (2.f * a);
    return 2;
}

bool capIntersect(const glm::vec3 &p, const glm::vec3 &d, float y, const glm::vec3 &normal, Hit &hit) {
    if (std::abs(d.y) < 1e-8f) {
        return false;
    }
    float t = (y - p.y) / d.y;
    glm::vec3 point = p + t * d;
    if (point.x * point.x + point.z * point.z <= kRadius * kRadius) {
        return consider(t, normal, hit);
    }
    return false;
}

}

namespace Intersect {

bool sphere(const glm::vec3 &p, const glm::vec3 &d, Hit &hit) {
    float roots[2];
    int count = solveQuadratic(glm::dot(d, d), 2.f * glm::dot(p, d), glm::dot(p, p) - kRadius * kRadius, roots);
    bool found = false;
    for (int i = 0; i < count; i++) {
        glm::vec3 point = p + roots[i] * d;
        found |= consider(roots[i], glm::normalize(point), hit);
    }
    return found;
}

bool cube(const glm::vec3 &p, const glm::vec3 &d, Hit &hit) {
    bool found = false;
    for (int axis = 0; axis < 3; axis++) {
        if (std::abs(d[axis]) < 1e-8f) {
            continue;
        }
        int u = (axis + 1) % 3;
        int v = (axis + 2) % 3;
        for (float side : {-kHalfHeight, kHalfHeight}) {
            float t = (side - p[axis]) / d[axis];
            glm::vec3 point = p + t * d;
            if (std::abs(point[u]) <= kHalfHeight && std::abs(point[v]) <= kHalfHeight) {
                glm::vec3 normal(0.f);
                normal[axis] = side > 0.f ? 1.f : -1.f;
                found |= consider(t, normal, hit);
            }
        }
    }
    return found;
}

bool cylinder(const glm::vec3 &p, const glm::vec3 &d, Hit &hit) {
    bool found = false;
    float roots[2];
    float a = d.x * d.x + d.z * d.z;
    float b = 2.f * (p.x * d.x + p.z * d.z);
    float c = p.x * p.x + p.z * p.z - kRadius * kRadius;
    int count = std::abs(a) < 1e-8f ? 0 : solveQuadratic(a, b, c, roots);
    for (int i = 0; i < count; i++) {
        glm::vec3 point = p + roots[i] * d;
        if (std::abs(point.y) <= kHalfHeight) {
            found |= consider(roots[i], glm::normalize(glm::vec3(point.x, 0.f, point.z)), hit);
        }
    }
    found |= capIntersect(p, d, kHalfHeight, glm::vec3(0.f, 1.f, 0.f), hit);
    found |= capIntersect(p, d, -kHalfHeight, glm::vec3(0.f, -1.f, 0.f), hit);
    return found;
}

bool cone(const glm::vec3 &p, const glm::vec3 &d, Hit &hit) {
    bool found = false;
    float roots[2];
    float py = p.y - kHalfHeight;
    float a = d.x * d.x + d.z * d.z - 0.25f * d.y * d.y;
    float b = 2.f * (p.x * d.x + p.z * d.z) - 0.5f * py * d.y;
    float c = p.x * p.x + p.z * p.z - 0.25f * py * py;
    int count = solveQuadratic(a, b, c, roots);
    for (int i = 0; i < count; i++) {
        glm::vec3 point = p + roots[i] * d;
        if (point.y >= -kHalfHeight && point.y <= kHalfHeight) {
            glm::vec3 normal(2.f * point.x, 0.25f - 0.5f * point.y, 2.f * point.z);
            found |= consider(roots[i], glm::normalize(normal), hit);
        }
    }
    found |= capIntersect(p, d, -kHalfHeight, glm::vec3(0.f, -1.f, 0.f), hit);
    return found;
}

bool primitive(PrimitiveType type, const glm::vec3 &p, const glm::vec3 &d, Hit &hit) {
    switch (type) {
    case PrimitiveType::PRIMITIVE_SPHERE:
        return sphere(p, d, hit);
    case PrimitiveType::PRIMITIVE_CUBE:
        return cube(p, d, hit);
    case PrimitiveType::PRIMITIVE_CYLINDER:
        return cylinder(p, d, hit);
    case PrimitiveType::PRIMITIVE_CONE:
        return cone(p, d, hit);
    default:
        return false;
    }
}

}
