#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "objloader.h"

struct Hit;

class TriangleMesh {
public:
    explicit TriangleMesh(MeshData data);

    bool intersect(const glm::vec3 &origin, const glm::vec3 &direction, Hit &hit) const;
    bool any(const glm::vec3 &origin, const glm::vec3 &direction, float maxT) const;
    int triangleCount() const;

private:
    struct Bounds {
        glm::vec3 min{1e30f};
        glm::vec3 max{-1e30f};

        void grow(const glm::vec3 &p);
        void grow(const Bounds &b);
        bool hit(const glm::vec3 &origin, const glm::vec3 &inverseDirection, float maxT) const;
    };

    struct Node {
        Bounds bounds;
        int left = -1;
        int right = -1;
        int first = 0;
        int count = 0;
    };

    int build(int first, int count);
    bool triangle(int index, const glm::vec3 &origin, const glm::vec3 &direction, float maxT, float &t, glm::vec2 &barycentric) const;
    template <typename Visit>
    void traverse(const glm::vec3 &origin, const glm::vec3 &direction, float &maxT, Visit visit) const;

    MeshData m_data;
    std::vector<int> m_order;
    std::vector<glm::vec3> m_centroids;
    std::vector<Node> m_nodes;
};
