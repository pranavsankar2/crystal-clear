#include "sdf.h"

#include <algorithm>
#include <cmath>

namespace Sdf {

float sphere(const glm::vec3 &p, float radius) {
    return glm::length(p) - radius;
}

float box(const glm::vec3 &p, const glm::vec3 &halfExtents) {
    glm::vec3 q = glm::abs(p) - halfExtents;
    return glm::length(glm::max(q, glm::vec3(0.f))) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f);
}

float roundBox(const glm::vec3 &p, const glm::vec3 &halfExtents, float radius) {
    return box(p, halfExtents - glm::vec3(radius)) - radius;
}

float cylinder(const glm::vec3 &p, float radius, float halfHeight) {
    glm::vec2 d = glm::abs(glm::vec2(glm::length(glm::vec2(p.x, p.z)), p.y)) - glm::vec2(radius, halfHeight);
    return std::min(std::max(d.x, d.y), 0.f) + glm::length(glm::max(d, glm::vec2(0.f)));
}

float cappedCone(const glm::vec3 &p, float halfHeight, float bottomRadius, float topRadius) {
    glm::vec2 q(glm::length(glm::vec2(p.x, p.z)), p.y);
    glm::vec2 k1(topRadius, halfHeight);
    glm::vec2 k2(topRadius - bottomRadius, 2.f * halfHeight);
    glm::vec2 ca(q.x - std::min(q.x, q.y < 0.f ? bottomRadius : topRadius), std::abs(q.y) - halfHeight);
    glm::vec2 cb = q - k1 + k2 * std::clamp(glm::dot(k1 - q, k2) / glm::dot(k2, k2), 0.f, 1.f);
    float s = (cb.x < 0.f && ca.y < 0.f) ? -1.f : 1.f;
    return s * std::sqrt(std::min(glm::dot(ca, ca), glm::dot(cb, cb)));
}

float torus(const glm::vec3 &p, float majorRadius, float minorRadius) {
    glm::vec2 q(glm::length(glm::vec2(p.x, p.z)) - majorRadius, p.y);
    return glm::length(q) - minorRadius;
}

float capsule(const glm::vec3 &p, const glm::vec3 &a, const glm::vec3 &b, float radius) {
    glm::vec3 pa = p - a;
    glm::vec3 ba = b - a;
    float h = std::clamp(glm::dot(pa, ba) / glm::dot(ba, ba), 0.f, 1.f);
    return glm::length(pa - ba * h) - radius;
}

float hexPrism(const glm::vec3 &p, float apothem, float halfHeight) {
    const glm::vec3 k(-0.8660254f, 0.5f, 0.57735f);
    glm::vec3 a = glm::abs(p);
    glm::vec2 xz(a.x, a.z);
    xz -= 2.f * std::min(glm::dot(glm::vec2(k.x, k.y), xz), 0.f) * glm::vec2(k.x, k.y);
    glm::vec2 d(glm::length(xz - glm::vec2(std::clamp(xz.x, -k.z * apothem, k.z * apothem), apothem)) * (xz.y - apothem < 0.f ? -1.f : 1.f),
                a.y - halfHeight);
    return std::min(std::max(d.x, d.y), 0.f) + glm::length(glm::max(d, glm::vec2(0.f)));
}

float plane(const glm::vec3 &p, const glm::vec3 &normal, float offset) {
    return glm::dot(p, normal) - offset;
}

float crystal(const glm::vec3 &p, float apothem, float halfHeight, float tipHeight) {
    float body = hexPrism(p, apothem, halfHeight + tipHeight);
    float slope = tipHeight / apothem;
    float invLength = 1.f / std::sqrt(1.f + slope * slope);
    glm::vec3 a = glm::abs(p);
    float radial = std::max(a.x * 0.8660254f + a.z * 0.5f, a.z);
    float tip = (radial * slope + (p.y - halfHeight - tipHeight)) * invLength;
    return intersect(body, tip);
}

float unite(float a, float b) {
    return std::min(a, b);
}

float subtract(float a, float b) {
    return std::max(a, -b);
}

float intersect(float a, float b) {
    return std::max(a, b);
}

float smoothUnite(float a, float b, float k) {
    if (k <= 0.f) {
        return std::min(a, b);
    }
    float h = std::max(k - std::abs(a - b), 0.f) / k;
    return std::min(a, b) - h * h * k * 0.25f;
}

float smoothSubtract(float a, float b, float k) {
    return -smoothUnite(-a, b, k);
}

glm::vec3 repeat(const glm::vec3 &p, const glm::vec3 &period) {
    return p - period * glm::round(p / period);
}

glm::vec3 repeatLimited(const glm::vec3 &p, float period, const glm::vec3 &limit) {
    return p - period * glm::clamp(glm::round(p / period), -limit, limit);
}

glm::vec3 rotateY(const glm::vec3 &p, float angle) {
    float c = std::cos(angle);
    float s = std::sin(angle);
    return glm::vec3(c * p.x - s * p.z, p.y, s * p.x + c * p.z);
}

glm::vec3 rotateZ(const glm::vec3 &p, float angle) {
    float c = std::cos(angle);
    float s = std::sin(angle);
    return glm::vec3(c * p.x - s * p.y, s * p.x + c * p.y, p.z);
}

glm::vec3 rotateX(const glm::vec3 &p, float angle) {
    float c = std::cos(angle);
    float s = std::sin(angle);
    return glm::vec3(p.x, c * p.y - s * p.z, s * p.y + c * p.z);
}

}
