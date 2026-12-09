#pragma once

#include <functional>
#include <vector>
#include <glm/glm.hpp>
#include "utils/scenedata.h"

struct SceneObject;

using DistanceFunction = std::function<float(const glm::vec3 &)>;

struct SdfShape {
    DistanceFunction distance;
    glm::mat4 inverseCtm{1.f};
    glm::mat3 normalMatrix{1.f};
    float distanceScale = 1.f;
    SceneMaterial material{};
    const SceneObject *source = nullptr;

    float evaluate(const glm::vec3 &worldPoint) const;
};

struct SdfSample {
    float distance;
    int shape;
};

class SdfScene {
public:
    void add(SdfShape shape);
    void add(const DistanceFunction &distance, const SceneMaterial &material, const glm::mat4 &ctm = glm::mat4(1.f));
    void addObjects(const std::vector<SceneObject> &objects);

    SdfSample sample(const glm::vec3 &point) const;
    float distance(const glm::vec3 &point) const;
    float distance(int shape, const glm::vec3 &point) const;
    SdfSample nearestSurface(const glm::vec3 &point) const;
    void distances(const glm::vec3 &point, std::vector<float> &values) const;
    glm::vec3 normal(int shape, const glm::vec3 &point) const;
    glm::vec3 objectNormal(int shape, const glm::vec3 &point) const;

    const SdfShape &shape(int index) const;
    bool empty() const;
    int size() const;

private:
    std::vector<SdfShape> m_shapes;
};
