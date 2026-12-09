#include "marcher.h"
#include "sdf/sdfscene.h"

#include <algorithm>
#include <cmath>
#include <vector>

Marcher::Marcher(const SdfScene &scene, const MarchSettings &settings) :
    m_scene(scene),
    m_settings(settings)
{}

const MarchSettings &Marcher::settings() const {
    return m_settings;
}

const MarchStats &Marcher::stats() const {
    return m_stats;
}

MarchResult Marcher::march(const Ray &ray, float minDistance, float maxDistance) const {
    float limit = std::min(maxDistance, m_settings.maxDistance);
    MarchResult result = m_settings.method == MarchMethod::FixedStep
        ? fixedStep(ray, minDistance, limit)
        : sphereTrace(ray, minDistance, limit);
    m_stats.record(static_cast<std::uint64_t>(result.steps), result.hit);
    return result;
}

MarchResult Marcher::fixedStep(const Ray &ray, float minDistance, float maxDistance) const {
    std::vector<float> previous;
    std::vector<float> current;
    m_scene.distances(ray.at(minDistance), previous);
    int steps = 1;
    float previousT = minDistance;
    for (float t = minDistance + m_settings.stepSize; t <= maxDistance; t += m_settings.stepSize) {
        m_scene.distances(ray.at(t), current);
        steps++;
        MarchResult best{false, maxDistance, -1, 0};
        for (int i = 0; i < static_cast<int>(current.size()); i++) {
            bool before = previous[i] > 0.f;
            if (before == (current[i] > 0.f)) {
                continue;
            }
            float hitT = refine(ray, i, previousT, t, before);
            steps += m_settings.refinementSteps;
            if (!best.hit || hitT < best.t) {
                best = {true, hitT, i, 0};
            }
        }
        if (best.hit) {
            best.steps = steps;
            return best;
        }
        std::swap(previous, current);
        previousT = t;
    }
    return {false, maxDistance, -1, steps};
}

float Marcher::refine(const Ray &ray, int shape, float before, float after, bool startPositive) const {
    for (int i = 0; i < m_settings.refinementSteps; i++) {
        float middle = 0.5f * (before + after);
        if ((m_scene.distance(shape, ray.at(middle)) > 0.f) == startPositive) {
            before = middle;
        } else {
            after = middle;
        }
    }
    return before;
}

MarchResult Marcher::sphereTrace(const Ray &ray, float minDistance, float maxDistance) const {
    float t = minDistance;
    float omega = std::clamp(m_settings.relaxation, 1.f, 1.99f);
    float previousRadius = 0.f;
    float stepLength = 0.f;
    for (int step = 0; step < m_settings.maxSteps; step++) {
        SdfSample sample = m_scene.nearestSurface(ray.at(t));
        float radius = sample.distance;
        bool overshot = omega > 1.f && radius + previousRadius < stepLength;
        if (overshot) {
            stepLength -= omega * stepLength;
            omega = 1.f;
        } else {
            if (sample.distance < m_settings.epsilon * std::max(1.f, t)) {
                return {true, t, sample.shape, step + 1};
            }
            stepLength = sample.distance * omega;
        }
        previousRadius = radius;
        t += stepLength;
        if (t > maxDistance) {
            return {false, maxDistance, -1, step + 1};
        }
    }
    return {false, t, -1, m_settings.maxSteps};
}
