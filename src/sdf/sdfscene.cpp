#include "sdfscene.h"
#include "sdf.h"
#include "raytracer/raytracescene.h"

#include <cmath>
#include <limits>

namespace {

constexpr float kGradientStep = 5e-4f;

float minimumScale(const glm::mat4 &ctm) {
    glm::mat3 inverse = glm::inverse(glm::mat3(ctm));
    glm::mat3 gram = glm::transpose(inverse) * inverse;
    glm::vec3 v = glm::normalize(glm::vec3(1.f, 0.7f, 0.3f));
    float eigenvalue = 0.f;
    for (int i = 0; i < 64; i++) {
        glm::vec3 next = gram * v;
        eigenvalue = glm::length(next);
        if (eigenvalue <= 0.f) {
            return 1.f;
        }
        v = next / eigenvalue;
    }
    return 1.f / std::sqrt(eigenvalue);
}

DistanceFunction primitiveDistance(PrimitiveType type) {
    switch (type) {
    case PrimitiveType::PRIMITIVE_SPHERE:
        return [](const glm::vec3 &p) { return Sdf::sphere(p, 0.5f); };
    case PrimitiveType::PRIMITIVE_CUBE:
        return [](const glm::vec3 &p) { return Sdf::box(p, glm::vec3(0.5f)); };
    case PrimitiveType::PRIMITIVE_CYLINDER:
        return [](const glm::vec3 &p) { return Sdf::cylinder(p, 0.5f, 0.5f); };
    case PrimitiveType::PRIMITIVE_CONE:
        return [](const glm::vec3 &p) { return Sdf::cappedCone(p, 0.5f, 0.5f, 0.f); };
    default:
        return nullptr;
    }
}

template <typename F>
glm::vec3 gradient(const F &f, const glm::vec3 &p) {
    const glm::vec2 k(1.f, -1.f);
    const float h = kGradientStep;
    glm::vec3 a(k.x, k.y, k.y);
    glm::vec3 b(k.y, k.y, k.x);
    glm::vec3 c(k.y, k.x, k.y);
    glm::vec3 d(k.x, k.x, k.x);
    glm::vec3 g = a * f(p + a * h) + b * f(p + b * h) + c * f(p + c * h) + d * f(p + d * h);
    float length = glm::length(g);
    return length > 0.f ? g / length : glm::vec3(0.f, 1.f, 0.f);
}

}

float SdfShape::evaluate(const glm::vec3 &worldPoint) const {
    return distance(glm::vec3(inverseCtm * glm::vec4(worldPoint, 1.f))) * distanceScale;
}

void SdfScene::add(SdfShape shape) {
    m_shapes.push_back(std::move(shape));
}

void SdfScene::add(const DistanceFunction &distance, const SceneMaterial &material, const glm::mat4 &ctm) {
    glm::mat4 inverse = glm::inverse(ctm);
    add(SdfShape{distance, inverse, glm::transpose(glm::mat3(inverse)), minimumScale(ctm), material, nullptr});
}

void SdfScene::addObjects(const std::vector<SceneObject> &objects) {
    for (const SceneObject &object : objects) {
        DistanceFunction distance = primitiveDistance(object.primitive.type);
        if (!distance) {
            continue;
        }
        add(SdfShape{distance, object.inverseCtm, object.normalMatrix, minimumScale(object.ctm), object.primitive.material, &object});
    }
}

SdfSample SdfScene::sample(const glm::vec3 &point) const {
    SdfSample best{std::numeric_limits<float>::infinity(), -1};
    for (int i = 0; i < static_cast<int>(m_shapes.size()); i++) {
        float d = m_shapes[i].evaluate(point);
        if (d < best.distance) {
            best = {d, i};
        }
    }
    return best;
}

float SdfScene::distance(const glm::vec3 &point) const {
    return sample(point).distance;
}

float SdfScene::distance(int shape, const glm::vec3 &point) const {
    return m_shapes[shape].evaluate(point);
}

SdfSample SdfScene::nearestSurface(const glm::vec3 &point) const {
    SdfSample best{std::numeric_limits<float>::infinity(), -1};
    for (int i = 0; i < static_cast<int>(m_shapes.size()); i++) {
        float d = std::abs(m_shapes[i].evaluate(point));
        if (d < best.distance) {
            best = {d, i};
        }
    }
    return best;
}

void SdfScene::distances(const glm::vec3 &point, std::vector<float> &values) const {
    values.resize(m_shapes.size());
    for (int i = 0; i < static_cast<int>(m_shapes.size()); i++) {
        values[i] = m_shapes[i].evaluate(point);
    }
}

glm::vec3 SdfScene::normal(int shape, const glm::vec3 &point) const {
    const SdfShape &s = m_shapes[shape];
    return gradient([&](const glm::vec3 &p) { return s.evaluate(p); }, point);
}

glm::vec3 SdfScene::objectNormal(int shape, const glm::vec3 &point) const {
    const SdfShape &s = m_shapes[shape];
    glm::vec3 local = glm::vec3(s.inverseCtm * glm::vec4(point, 1.f));
    return gradient(s.distance, local);
}

const SdfShape &SdfScene::shape(int index) const {
    return m_shapes[index];
}

bool SdfScene::empty() const {
    return m_shapes.empty();
}

int SdfScene::size() const {
    return static_cast<int>(m_shapes.size());
}
