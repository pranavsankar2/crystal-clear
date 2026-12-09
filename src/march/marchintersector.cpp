#include "marchintersector.h"
#include "sdf/sdfscene.h"

#include <algorithm>

namespace {

constexpr float kStartOffset = 1e-3f;

}

MarchIntersector::MarchIntersector(const SdfScene &scene, const MarchSettings &settings, std::vector<const SceneObject *> meshes) :
    m_scene(scene),
    m_marcher(scene, settings),
    m_meshes(std::move(meshes))
{}

bool MarchIntersector::closest(const Ray &ray, float maxDistance, SurfaceHit &hit) const {
    bool found = m_meshes.closest(ray, maxDistance, hit);
    float limit = found ? hit.t : maxDistance;
    MarchResult result = m_marcher.march(ray, kStartOffset, limit);
    if (!result.hit || result.shape < 0) {
        return found;
    }
    const SdfShape &shape = m_scene.shape(result.shape);
    glm::vec3 point = ray.at(result.t);
    hit.t = result.t;
    hit.normal = m_scene.normal(result.shape, point);
    hit.objectNormal = m_scene.objectNormal(result.shape, point);
    hit.material = &shape.material;
    hit.object = shape.source;
    return true;
}

bool MarchIntersector::occluded(const Ray &ray, float maxDistance) const {
    return m_meshes.occluded(ray, maxDistance) || m_marcher.march(ray, kStartOffset, maxDistance).hit;
}

float MarchIntersector::surfaceOffset() const {
    return std::max(20.f * m_marcher.settings().epsilon, 2e-3f);
}

const MarchStats &MarchIntersector::stats() const {
    return m_marcher.stats();
}
