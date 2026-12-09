#pragma once

#include "ray.h"

struct SceneObject;
struct Hit;

namespace ObjectIntersect {
    bool closest(const SceneObject &object, const Ray &ray, Hit &hit);
    bool any(const SceneObject &object, const Ray &ray, float maxDistance);
}
