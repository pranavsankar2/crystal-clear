#pragma once

#include "render/analyticintersector.h"
#include "marcher.h"

class SdfScene;

class MarchIntersector : public Intersector {
public:
    MarchIntersector(const SdfScene &scene, const MarchSettings &settings, std::vector<const SceneObject *> meshes);

    bool closest(const Ray &ray, float maxDistance, SurfaceHit &hit) const override;
    bool occluded(const Ray &ray, float maxDistance) const override;
    float surfaceOffset() const override;
    const MarchStats &stats() const;

private:
    const SdfScene &m_scene;
    Marcher m_marcher;
    AnalyticIntersector m_meshes;
};
