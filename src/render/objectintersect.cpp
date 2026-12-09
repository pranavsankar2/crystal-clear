#include "objectintersect.h"
#include "raytracer/intersect.h"
#include "raytracer/raytracescene.h"
#include "mesh/trianglemesh.h"

namespace ObjectIntersect {

bool closest(const SceneObject &object, const Ray &ray, Hit &hit) {
    glm::vec3 p = glm::vec3(object.inverseCtm * glm::vec4(ray.origin, 1.f));
    glm::vec3 d = glm::vec3(object.inverseCtm * glm::vec4(ray.direction, 0.f));
    if (object.mesh) {
        return object.mesh->intersect(p, d, hit);
    }
    return Intersect::primitive(object.primitive.type, p, d, hit);
}

bool any(const SceneObject &object, const Ray &ray, float maxDistance) {
    glm::vec3 p = glm::vec3(object.inverseCtm * glm::vec4(ray.origin, 1.f));
    glm::vec3 d = glm::vec3(object.inverseCtm * glm::vec4(ray.direction, 0.f));
    if (object.mesh) {
        return object.mesh->any(p, d, maxDistance);
    }
    Hit blocker{maxDistance, glm::vec3(0.f)};
    return Intersect::primitive(object.primitive.type, p, d, blocker);
}

}
