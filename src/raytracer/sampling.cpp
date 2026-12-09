#include "sampling.h"
#include "raytracescene.h"

#include <algorithm>
#include <cmath>

namespace {

glm::vec3 transfer(const glm::vec3 &dOrigin, const glm::vec3 &dDirection, float t, const glm::vec3 &direction, const glm::vec3 &normal) {
    glm::vec3 offset = dOrigin + t * dDirection;
    float facing = glm::dot(direction, normal);
    return std::abs(facing) < 1e-6f ? offset : offset - glm::dot(offset, normal) / facing * direction;
}

}

glm::vec2 sampleOffset(SuperSamplerPattern pattern, int i, int j, int side, std::mt19937 &generator) {
    if (pattern == SuperSamplerPattern::Grid) {
        return glm::vec2((i + 0.5f) / side, (j + 0.5f) / side);
    }
    std::uniform_real_distribution<float> jitter(0.f, 1.f);
    float x = jitter(generator);
    float y = jitter(generator);
    return pattern == SuperSamplerPattern::Random ? glm::vec2(x, y) : glm::vec2((i + x) / side, (j + y) / side);
}

RayDifferential RayDifferential::eyeRay(const glm::vec3 &unnormalizedDirection, const glm::vec3 &stepX, const glm::vec3 &stepY) {
    float length = glm::length(unnormalizedDirection);
    glm::vec3 d = unnormalizedDirection / length;
    auto derivative = [&](const glm::vec3 &step) { return (step - glm::dot(d, step) * d) / length; };
    return {glm::vec3(0.f), glm::vec3(0.f), derivative(stepX), derivative(stepY)};
}

SurfaceDifferential RayDifferential::atHit(float t, const glm::vec3 &direction, const glm::vec3 &normal) const {
    return {transfer(originX, directionX, t, direction, normal), transfer(originY, directionY, t, direction, normal)};
}

float mipLevel(const SceneObject &object, const glm::vec3 &objectPosition, const glm::vec3 &objectNormal, const SurfaceDifferential &surface) {
    const MipMap &mipmap = *object.texture;
    const SceneFileMap &map = object.primitive.material.textureMap;
    glm::mat2x3 gradient = TextureMapping::gradient(object.primitive.type, objectPosition, objectNormal);
    glm::vec2 texels(map.repeatU * mipmap.level(0).width, map.repeatV * mipmap.level(0).height);
    auto footprint = [&](const glm::vec3 &dP) {
        glm::vec3 local = glm::mat3(object.inverseCtm) * dP;
        return glm::length(glm::vec2(glm::dot(gradient[0], local), glm::dot(gradient[1], local)) * texels);
    };
    float rho = std::max(footprint(surface.dPdx), footprint(surface.dPdy));
    return std::clamp(std::log2(std::max(rho, 1e-8f)), 0.f, static_cast<float>(mipmap.levelCount() - 1));
}
