#pragma once

#include <glm/glm.hpp>
#include "utils/ini_utils.h"
#include "utils/rgba.h"
#include "render/ray.h"
#include "sampling.h"

#define RAY_TRACE_MAX_DEPTH 4
#define RAY_TRACE_DEFAULT_SPP 64

class RayTraceScene;
class Intersector;
struct SceneObject;
struct SurfaceHit;

class RayTracer
{
public:
    struct Config {
        bool enableShadow        = false;
        bool enableReflection    = false;
        bool enableRefraction    = false;
        bool enableTextureMap    = false;
        TextureFilterType textureFilterType = TextureFilterType::Nearest;
        bool enableParallelism   = false;
        bool enableSuperSample   = false;
        bool enableAcceleration  = false;
        bool enableDepthOfField  = false;
        int maxRecursiveDepth    = RAY_TRACE_MAX_DEPTH;
        int samplesPerPixel      = RAY_TRACE_DEFAULT_SPP;
        SuperSamplerPattern superSamplerPattern = SuperSamplerPattern::Grid;
        bool onlyRenderNormals   = false;
        bool enableMipMapping    = false;
        bool mipDebugColors      = false;
    };

    struct Context {
        const RayTraceScene &scene;
        const Intersector &intersector;
    };

public:
    RayTracer(Config config);

    void render(RGBA *imageData, const Context &context) const;

private:
    glm::vec3 computeColor(const Ray &ray, const RayDifferential &differential, const Context &context, int depth) const;
    glm::vec3 shadeSurface(const Ray &ray, const SurfaceHit &hit, const RayDifferential &differential, const Context &context, int depth) const;
    glm::vec3 textureColor(const SceneObject &object, const glm::vec3 &position, const glm::vec3 &objectNormal, const SurfaceDifferential &surface) const;
    float lightVisibility(const glm::vec3 &origin, const glm::vec3 &toLight, float distance, const Context &context) const;
    int samplesPerSide() const;

    const Config m_config;
};
