#include "objloader.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace {

int parseIndex(const std::string &token, int count) {
    int index = std::stoi(token.substr(0, token.find('/')));
    return index < 0 ? count + index : index - 1;
}

void computeNormals(MeshData &mesh) {
    mesh.normals.assign(mesh.positions.size(), glm::vec3(0.f));
    for (const glm::uvec3 &tri : mesh.triangles) {
        glm::vec3 a = mesh.positions[tri.x];
        glm::vec3 b = mesh.positions[tri.y];
        glm::vec3 c = mesh.positions[tri.z];
        glm::vec3 weighted = glm::cross(b - a, c - a);
        mesh.normals[tri.x] += weighted;
        mesh.normals[tri.y] += weighted;
        mesh.normals[tri.z] += weighted;
    }
    for (glm::vec3 &normal : mesh.normals) {
        float length = glm::length(normal);
        normal = length > 0.f ? normal / length : glm::vec3(0.f, 1.f, 0.f);
    }
}

}

namespace ObjLoader {

bool load(const std::string &path, MeshData &mesh) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Could not open mesh \"" << path << "\"" << std::endl;
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream stream(line);
        std::string type;
        stream >> type;
        if (type == "v") {
            glm::vec3 p;
            stream >> p.x >> p.y >> p.z;
            mesh.positions.push_back(p);
        } else if (type == "f") {
            std::vector<int> indices;
            std::string token;
            while (stream >> token) {
                indices.push_back(parseIndex(token, static_cast<int>(mesh.positions.size())));
            }
            for (size_t i = 2; i < indices.size(); i++) {
                mesh.triangles.emplace_back(indices[0], indices[i - 1], indices[i]);
            }
        }
    }
    for (const glm::uvec3 &tri : mesh.triangles) {
        if (tri.x >= mesh.positions.size() || tri.y >= mesh.positions.size() || tri.z >= mesh.positions.size()) {
            std::cerr << "Mesh \"" << path << "\" has an out of range face index" << std::endl;
            return false;
        }
    }
    computeNormals(mesh);
    return !mesh.triangles.empty();
}

}
