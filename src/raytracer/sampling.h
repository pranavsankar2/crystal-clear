#pragma once

#include <random>
#include <glm/glm.hpp>
#include "utils/ini_utils.h"

struct SceneObject;

glm::vec2 sampleOffset(SuperSamplerPattern pattern, int i, int j, int side, std::mt19937 &generator);

struct SurfaceDifferential {
    glm::vec3 dPdx;
    glm::vec3 dPdy;
};

struct RayDifferential {
    glm::vec3 originX{0.f};
    glm::vec3 originY{0.f};
    glm::vec3 directionX{0.f};
    glm::vec3 directionY{0.f};

    static RayDifferential eyeRay(const glm::vec3 &unnormalizedDirection, const glm::vec3 &stepX, const glm::vec3 &stepY);
    SurfaceDifferential atHit(float t, const glm::vec3 &direction, const glm::vec3 &normal) const;
};

float mipLevel(const SceneObject &object, const glm::vec3 &objectPosition, const glm::vec3 &objectNormal, const SurfaceDifferential &surface);
