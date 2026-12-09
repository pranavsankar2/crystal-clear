#pragma once

#include "ray.h"
#include "surfacehit.h"

class Intersector {
public:
    virtual ~Intersector() = default;

    virtual bool closest(const Ray &ray, float maxDistance, SurfaceHit &hit) const = 0;
    virtual bool occluded(const Ray &ray, float maxDistance) const = 0;
    virtual float surfaceOffset() const = 0;
};
