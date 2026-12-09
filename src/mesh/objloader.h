#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>

struct MeshData {
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::uvec3> triangles;
};

namespace ObjLoader {
    bool load(const std::string &path, MeshData &mesh);
}
