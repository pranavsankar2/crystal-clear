#pragma once

#include <vector>
#include "intersector.h"

struct SceneObject;

class AnalyticIntersector : public Intersector {
public:
    explicit AnalyticIntersector(std::vector<const SceneObject *> objects);

    bool closest(const Ray &ray, float maxDistance, SurfaceHit &hit) const override;
    bool occluded(const Ray &ray, float maxDistance) const override;
    float surfaceOffset() const override;

private:
    std::vector<const SceneObject *> m_objects;
};
