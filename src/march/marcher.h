#pragma once

#include "render/ray.h"
#include "marchstats.h"

class SdfScene;

enum class MarchMethod {
    FixedStep,
    SphereTracing,
};

struct MarchSettings {
    MarchMethod method = MarchMethod::SphereTracing;
    float stepSize = 0.01f;
    float epsilon = 1e-4f;
    float maxDistance = 100.f;
    int maxSteps = 512;
    int refinementSteps = 12;
    float relaxation = 1.f;
};

struct MarchResult {
    bool hit = false;
    float t = 0.f;
    int shape = -1;
    int steps = 0;
};

class Marcher {
public:
    Marcher(const SdfScene &scene, const MarchSettings &settings);

    MarchResult march(const Ray &ray, float minDistance, float maxDistance) const;
    const MarchSettings &settings() const;
    const MarchStats &stats() const;

private:
    MarchResult fixedStep(const Ray &ray, float minDistance, float maxDistance) const;
    MarchResult sphereTrace(const Ray &ray, float minDistance, float maxDistance) const;
    float refine(const Ray &ray, int shape, float before, float after, bool startPositive) const;

    const SdfScene &m_scene;
    MarchSettings m_settings;
    mutable MarchStats m_stats;
};
