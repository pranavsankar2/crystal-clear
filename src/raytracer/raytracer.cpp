#include "raytracer.h"
#include "raytracescene.h"
#include "lighting.h"
#include "render/intersector.h"
#include "render/surfacehit.h"

#include <QtConcurrent>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

RayTracer::RayTracer(Config config) :
    m_config(config)
{}

namespace {

std::uint8_t toChannel(float value) {
    return static_cast<std::uint8_t>(255.f * std::clamp(value, 0.f, 1.f));
}

RGBA toRGBA(const glm::vec3 &color) {
    return RGBA{toChannel(color.r), toChannel(color.g), toChannel(color.b), 255};
}

}

int RayTracer::samplesPerSide() const {
    if (!m_config.enableSuperSample) {
        return 1;
    }
    return std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<float>(m_config.samplesPerPixel)))));
}

glm::vec3 RayTracer::textureColor(const SceneObject &object, const glm::vec3 &position, const glm::vec3 &objectNormal, const SurfaceDifferential &surface) const {
    const SceneFileMap &map = object.primitive.material.textureMap;
    glm::vec3 objectPosition = glm::vec3(object.inverseCtm * glm::vec4(position, 1.f));
    glm::vec2 uv = TextureMapping::uv(object.primitive.type, objectPosition, objectNormal);
    glm::vec2 st(uv.x * map.repeatU, (1.f - uv.y) * map.repeatV);
    if (!m_config.enableMipMapping) {
        return object.texture->sample(st, 0.f, m_config.textureFilterType, false);
    }
    float level = mipLevel(object, objectPosition, objectNormal, surface);
    return object.texture->sample(st, level, m_config.textureFilterType, m_config.mipDebugColors);
}

float RayTracer::lightVisibility(const glm::vec3 &origin, const glm::vec3 &toLight, float distance, const Context &context) const {
    if (!m_config.enableShadow) {
        return 1.f;
    }
    return context.intersector.occluded(Ray{origin, toLight}, distance) ? 0.f : 1.f;
}

glm::vec3 RayTracer::shadeSurface(const Ray &ray, const SurfaceHit &hit, const RayDifferential &differential, const Context &context, int depth) const {
    const SceneGlobalData &globals = context.scene.getGlobalData();
    const SceneMaterial &material = *hit.material;
    glm::vec3 normal = glm::dot(hit.normal, ray.direction) > 0.f ? -hit.normal : hit.normal;
    glm::vec3 position = ray.at(hit.t);
    glm::vec3 offsetOrigin = position + context.intersector.surfaceOffset() * normal;
    SurfaceDifferential surface = differential.atHit(hit.t, ray.direction, normal);

    glm::vec3 diffuse = globals.kd * glm::vec3(material.cDiffuse);
    if (m_config.enableTextureMap && hit.object && hit.object->texture) {
        glm::vec3 texel = textureColor(*hit.object, position, hit.objectNormal, surface);
        diffuse = material.blend * texel + (1.f - material.blend) * diffuse;
    }

    auto visibility = [&](const glm::vec3 &toLight, float distance) {
        return lightVisibility(offsetOrigin, toLight, distance, context);
    };
    glm::vec3 color = Lighting::shade(globals, context.scene.getLights(), material, position, normal, -ray.direction, diffuse, visibility);

    glm::vec3 reflectance = globals.ks * glm::vec3(material.cReflective);
    if (m_config.enableReflection && depth < m_config.maxRecursiveDepth && reflectance != glm::vec3(0.f)) {
        glm::vec3 reflected = glm::normalize(Lighting::reflect(ray.direction, normal));
        RayDifferential next{surface.dPdx, surface.dPdy, Lighting::reflect(differential.directionX, normal), Lighting::reflect(differential.directionY, normal)};
        color += reflectance * computeColor(Ray{offsetOrigin, reflected}, next, context, depth + 1);
    }
    return color;
}

glm::vec3 RayTracer::computeColor(const Ray &ray, const RayDifferential &differential, const Context &context, int depth) const {
    SurfaceHit hit;
    bool found = context.intersector.closest(ray, std::numeric_limits<float>::infinity(), hit);
    return found ? shadeSurface(ray, hit, differential, context, depth) : glm::vec3(0.f);
}

void RayTracer::render(RGBA *imageData, const Context &context) const {
    const RayTraceScene &scene = context.scene;
    const Camera &camera = scene.getCamera();
    const int width = scene.width();
    const int height = scene.height();

    const float viewHeight = 2.f * std::tan(camera.getHeightAngle() / 2.f);
    const float viewWidth = viewHeight * camera.getAspectRatio();
    const glm::mat4 inverseView = camera.getInverseViewMatrix();
    const glm::vec3 eye = glm::vec3(camera.getPosition());
    const SuperSamplerPattern pattern = m_config.enableSuperSample ? m_config.superSamplerPattern : SuperSamplerPattern::Grid;
    const int side = samplesPerSide();
    const glm::vec3 stepX = glm::mat3(inverseView) * glm::vec3(viewWidth / (width * side), 0.f, 0.f);
    const glm::vec3 stepY = glm::mat3(inverseView) * glm::vec3(0.f, viewHeight / (height * side), 0.f);

    auto renderRow = [&](int row) {
        std::mt19937 generator(static_cast<unsigned>(row) * 9781u + 1u);
        for (int col = 0; col < width; col++) {
            glm::vec3 color(0.f);
            for (int i = 0; i < side; i++) {
                for (int j = 0; j < side; j++) {
                    glm::vec2 offset = sampleOffset(pattern, i, j, side, generator);
                    float x = (static_cast<float>(col) + offset.x) / width - 0.5f;
                    float y = (static_cast<float>(height - row) - offset.y) / height - 0.5f;
                    glm::vec3 cameraDirection = glm::mat3(inverseView) * glm::vec3(viewWidth * x, viewHeight * y, -1.f);
                    Ray ray{eye, glm::normalize(cameraDirection)};

                    if (m_config.onlyRenderNormals) {
                        SurfaceHit hit;
                        bool found = context.intersector.closest(ray, std::numeric_limits<float>::infinity(), hit);
                        color += found ? (hit.normal + 1.f) / 2.f : glm::vec3(0.f);
                        continue;
                    }

                    RayDifferential differential = RayDifferential::eyeRay(cameraDirection, stepX, stepY);
                    color += computeColor(ray, differential, context, 0);
                }
            }
            imageData[row * width + col] = toRGBA(color / static_cast<float>(side * side));
        }
    };

    if (m_config.enableParallelism) {
        std::vector<int> rows(height);
        std::iota(rows.begin(), rows.end(), 0);
        QtConcurrent::blockingMap(rows, [&](const int &row) { renderRow(row); });
    } else {
        for (int row = 0; row < height; row++) {
            renderRow(row);
        }
    }
}
