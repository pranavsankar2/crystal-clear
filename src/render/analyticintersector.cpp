#include "analyticintersector.h"
#include "objectintersect.h"
#include "raytracer/raytracescene.h"
#include "raytracer/intersect.h"

AnalyticIntersector::AnalyticIntersector(std::vector<const SceneObject *> objects) :
    m_objects(std::move(objects))
{}

bool AnalyticIntersector::closest(const Ray &ray, float maxDistance, SurfaceHit &hit) const {
    Hit nearest{maxDistance, glm::vec3(0.f)};
    const SceneObject *found = nullptr;
    for (const SceneObject *object : m_objects) {
        if (ObjectIntersect::closest(*object, ray, nearest)) {
            found = object;
        }
    }
    if (found == nullptr) {
        return false;
    }
    hit.t = nearest.t;
    hit.objectNormal = nearest.normal;
    hit.normal = glm::normalize(found->normalMatrix * nearest.normal);
    hit.material = &found->primitive.material;
    hit.object = found;
    return true;
}

float AnalyticIntersector::surfaceOffset() const {
    return kEpsilon;
}

bool AnalyticIntersector::occluded(const Ray &ray, float maxDistance) const {
    for (const SceneObject *object : m_objects) {
        if (ObjectIntersect::any(*object, ray, maxDistance)) {
            return true;
        }
    }
    return false;
}
