#include "trianglemesh.h"
#include "raytracer/intersect.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace {

constexpr int kLeafSize = 4;
constexpr int kStackSize = 64;

}

void TriangleMesh::Bounds::grow(const glm::vec3 &p) {
    min = glm::min(min, p);
    max = glm::max(max, p);
}

void TriangleMesh::Bounds::grow(const Bounds &b) {
    min = glm::min(min, b.min);
    max = glm::max(max, b.max);
}

bool TriangleMesh::Bounds::hit(const glm::vec3 &origin, const glm::vec3 &inverseDirection, float maxT) const {
    glm::vec3 t0 = (min - origin) * inverseDirection;
    glm::vec3 t1 = (max - origin) * inverseDirection;
    glm::vec3 near = glm::min(t0, t1);
    glm::vec3 far = glm::max(t0, t1);
    float enter = std::max(std::max(near.x, near.y), std::max(near.z, 0.f));
    float exit = std::min(std::min(far.x, far.y), std::min(far.z, maxT));
    return enter <= exit;
}

TriangleMesh::TriangleMesh(MeshData data) :
    m_data(std::move(data))
{
    int count = static_cast<int>(m_data.triangles.size());
    m_order.resize(count);
    std::iota(m_order.begin(), m_order.end(), 0);
    m_centroids.reserve(count);
    for (const glm::uvec3 &tri : m_data.triangles) {
        m_centroids.push_back((m_data.positions[tri.x] + m_data.positions[tri.y] + m_data.positions[tri.z]) / 3.f);
    }
    m_nodes.reserve(2 * count / kLeafSize + 1);
    build(0, count);
}

int TriangleMesh::triangleCount() const {
    return static_cast<int>(m_data.triangles.size());
}

int TriangleMesh::build(int first, int count) {
    int index = static_cast<int>(m_nodes.size());
    m_nodes.emplace_back();
    Bounds bounds;
    Bounds centroidBounds;
    for (int i = first; i < first + count; i++) {
        const glm::uvec3 &tri = m_data.triangles[m_order[i]];
        bounds.grow(m_data.positions[tri.x]);
        bounds.grow(m_data.positions[tri.y]);
        bounds.grow(m_data.positions[tri.z]);
        centroidBounds.grow(m_centroids[m_order[i]]);
    }
    m_nodes[index].bounds = bounds;
    glm::vec3 extent = centroidBounds.max - centroidBounds.min;
    int axis = extent.x > extent.y ? (extent.x > extent.z ? 0 : 2) : (extent.y > extent.z ? 1 : 2);
    if (count <= kLeafSize || extent[axis] <= 0.f) {
        m_nodes[index].first = first;
        m_nodes[index].count = count;
        return index;
    }
    int half = count / 2;
    std::nth_element(m_order.begin() + first, m_order.begin() + first + half, m_order.begin() + first + count,
                     [&](int a, int b) { return m_centroids[a][axis] < m_centroids[b][axis]; });
    int left = build(first, half);
    int right = build(first + half, count - half);
    m_nodes[index].left = left;
    m_nodes[index].right = right;
    return index;
}

bool TriangleMesh::triangle(int index, const glm::vec3 &origin, const glm::vec3 &direction, float maxT, float &t, glm::vec2 &barycentric) const {
    const glm::uvec3 &tri = m_data.triangles[index];
    glm::vec3 a = m_data.positions[tri.x];
    glm::vec3 e1 = m_data.positions[tri.y] - a;
    glm::vec3 e2 = m_data.positions[tri.z] - a;
    glm::vec3 p = glm::cross(direction, e2);
    float determinant = glm::dot(e1, p);
    if (std::abs(determinant) < 1e-12f) {
        return false;
    }
    float inverse = 1.f / determinant;
    glm::vec3 s = origin - a;
    float u = glm::dot(s, p) * inverse;
    if (u < 0.f || u > 1.f) {
        return false;
    }
    glm::vec3 q = glm::cross(s, e1);
    float v = glm::dot(direction, q) * inverse;
    if (v < 0.f || u + v > 1.f) {
        return false;
    }
    float candidate = glm::dot(e2, q) * inverse;
    if (candidate <= kEpsilon || candidate >= maxT) {
        return false;
    }
    t = candidate;
    barycentric = glm::vec2(u, v);
    return true;
}

template <typename Visit>
void TriangleMesh::traverse(const glm::vec3 &origin, const glm::vec3 &direction, float &maxT, Visit visit) const {
    if (m_nodes.empty()) {
        return;
    }
    glm::vec3 inverseDirection = 1.f / direction;
    int stack[kStackSize];
    int top = 0;
    stack[top++] = 0;
    while (top > 0) {
        const Node &node = m_nodes[stack[--top]];
        if (!node.bounds.hit(origin, inverseDirection, maxT)) {
            continue;
        }
        if (node.left < 0) {
            for (int i = node.first; i < node.first + node.count; i++) {
                if (visit(m_order[i])) {
                    return;
                }
            }
            continue;
        }
        stack[top++] = node.right;
        stack[top++] = node.left;
    }
}

bool TriangleMesh::intersect(const glm::vec3 &origin, const glm::vec3 &direction, Hit &hit) const {
    float maxT = hit.t;
    int found = -1;
    glm::vec2 best(0.f);
    traverse(origin, direction, maxT, [&](int index) {
        float t;
        glm::vec2 barycentric;
        if (triangle(index, origin, direction, maxT, t, barycentric)) {
            maxT = t;
            found = index;
            best = barycentric;
        }
        return false;
    });
    if (found < 0) {
        return false;
    }
    const glm::uvec3 &tri = m_data.triangles[found];
    glm::vec3 normal = (1.f - best.x - best.y) * m_data.normals[tri.x] + best.x * m_data.normals[tri.y] + best.y * m_data.normals[tri.z];
    hit.t = maxT;
    hit.normal = glm::normalize(normal);
    return true;
}

bool TriangleMesh::any(const glm::vec3 &origin, const glm::vec3 &direction, float maxT) const {
    bool blocked = false;
    traverse(origin, direction, maxT, [&](int index) {
        float t;
        glm::vec2 barycentric;
        blocked = triangle(index, origin, direction, maxT, t, barycentric);
        return blocked;
    });
    return blocked;
}
