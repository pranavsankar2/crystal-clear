#include "sdflibrary.h"
#include "sdf.h"
#include "sdfscene.h"

#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <glm/gtc/matrix_transform.hpp>

namespace {

SceneMaterial material(const glm::vec3 &diffuse, const glm::vec3 &specular, float shininess, const glm::vec3 &reflective = glm::vec3(0.f)) {
    SceneMaterial m{};
    m.cAmbient = glm::vec4(diffuse * 0.25f, 1.f);
    m.cDiffuse = glm::vec4(diffuse, 1.f);
    m.cSpecular = glm::vec4(specular, 1.f);
    m.shininess = shininess;
    m.cReflective = glm::vec4(reflective, 1.f);
    return m;
}

glm::mat4 placement(const glm::vec3 &position, float yaw, float tilt, float scale) {
    glm::mat4 m = glm::translate(glm::mat4(1.f), position);
    m = glm::rotate(m, yaw, glm::vec3(0.f, 1.f, 0.f));
    m = glm::rotate(m, tilt, glm::vec3(0.f, 0.f, 1.f));
    return glm::scale(m, glm::vec3(scale));
}

void blend(const SdfLibraryParams &params, SdfScene &scene) {
    float k = params.smoothness;
    scene.add([k](const glm::vec3 &p) {
        float d = Sdf::sphere(p - glm::vec3(-0.55f, 0.f, 0.f), 0.5f);
        d = Sdf::smoothUnite(d, Sdf::sphere(p - glm::vec3(0.55f, 0.f, 0.f), 0.5f), k);
        d = Sdf::smoothUnite(d, Sdf::sphere(p - glm::vec3(0.f, 0.6f, 0.2f), 0.35f), k);
        d = Sdf::smoothUnite(d, Sdf::roundBox(p - glm::vec3(0.f, -0.55f, 0.f), glm::vec3(1.1f, 0.15f, 0.5f), 0.05f), k);
        return d;
    }, material(glm::vec3(0.85f, 0.45f, 0.55f), glm::vec3(0.8f), 30.f));
}

void csg(const SdfLibraryParams &, SdfScene &scene) {
    scene.add([](const glm::vec3 &p) {
        float body = Sdf::intersect(Sdf::box(p, glm::vec3(0.5f)), Sdf::sphere(p, 0.68f));
        float hole = Sdf::cylinder(p, 0.28f, 1.f);
        hole = Sdf::unite(hole, Sdf::cylinder(Sdf::rotateX(p, 1.5707963f), 0.28f, 1.f));
        hole = Sdf::unite(hole, Sdf::cylinder(Sdf::rotateZ(p, 1.5707963f), 0.28f, 1.f));
        return Sdf::subtract(body, hole);
    }, material(glm::vec3(0.35f, 0.6f, 0.9f), glm::vec3(0.9f), 40.f), placement(glm::vec3(-0.9f, 0.f, 0.f), 0.6f, 0.f, 1.f));
    scene.add([](const glm::vec3 &p) {
        return Sdf::smoothSubtract(Sdf::roundBox(p, glm::vec3(0.45f), 0.08f), Sdf::sphere(p - glm::vec3(0.f, 0.45f, 0.f), 0.4f), 0.08f);
    }, material(glm::vec3(0.9f, 0.7f, 0.3f), glm::vec3(0.9f), 40.f), placement(glm::vec3(0.9f, 0.f, 0.f), -0.5f, 0.f, 1.f));
}

void shapes(const SdfLibraryParams &, SdfScene &scene) {
    scene.add([](const glm::vec3 &p) { return Sdf::torus(p, 0.4f, 0.14f); },
              material(glm::vec3(0.9f, 0.4f, 0.3f), glm::vec3(1.f), 50.f), placement(glm::vec3(-1.5f, 0.f, 0.f), 0.f, 0.6f, 1.f));
    scene.add([](const glm::vec3 &p) { return Sdf::capsule(p, glm::vec3(0.f, -0.4f, 0.f), glm::vec3(0.f, 0.4f, 0.f), 0.2f); },
              material(glm::vec3(0.4f, 0.85f, 0.4f), glm::vec3(1.f), 50.f), placement(glm::vec3(-0.5f, 0.f, 0.f), 0.f, -0.4f, 1.f));
    scene.add([](const glm::vec3 &p) { return Sdf::hexPrism(p, 0.3f, 0.45f); },
              material(glm::vec3(0.4f, 0.5f, 0.95f), glm::vec3(1.f), 50.f), placement(glm::vec3(0.5f, 0.f, 0.f), 0.3f, 0.f, 1.f));
    scene.add([](const glm::vec3 &p) { return Sdf::crystal(p, 0.25f, 0.3f, 0.25f); },
              material(glm::vec3(0.2f, 0.85f, 0.8f), glm::vec3(1.f), 80.f), placement(glm::vec3(1.5f, 0.f, 0.f), 0.f, 0.f, 1.f));
}

void repeat(const SdfLibraryParams &params, SdfScene &scene) {
    float period = params.period;
    scene.add([period](const glm::vec3 &p) {
        glm::vec3 q = Sdf::repeat(glm::vec3(p.x, 0.f, p.z), glm::vec3(period, 1.f, period));
        q.y = p.y;
        float column = Sdf::cylinder(q - glm::vec3(0.f, 1.f, 0.f), 0.2f, 1.f);
        float cap = Sdf::sphere(q - glm::vec3(0.f, 2.25f, 0.f), 0.35f);
        return Sdf::smoothUnite(column, cap, 0.15f);
    }, material(glm::vec3(0.85f, 0.82f, 0.75f), glm::vec3(0.5f), 20.f));
    scene.add([](const glm::vec3 &p) { return Sdf::plane(p, glm::vec3(0.f, 1.f, 0.f), 0.f); },
              material(glm::vec3(0.5f, 0.5f, 0.55f), glm::vec3(0.2f), 10.f));
}

void crystals(const SdfLibraryParams &, SdfScene &scene) {
    struct Crystal { glm::vec3 position; float yaw; float tilt; float scale; bool teal; };
    const Crystal cluster[] = {
        {{0.f, 0.f, 0.f}, 0.f, 0.f, 1.f, true},
        {{0.35f, -0.1f, 0.1f}, 0.5f, -0.45f, 0.7f, true},
        {{-0.3f, -0.1f, 0.15f}, 1.1f, 0.4f, 0.75f, true},
        {{0.05f, -0.15f, -0.3f}, 2.f, 0.25f, 0.6f, true},
        {{-1.6f, -0.1f, -1.2f}, 0.3f, 0.2f, 0.8f, false},
        {{-1.35f, -0.15f, -1.0f}, 1.4f, -0.4f, 0.55f, false},
        {{1.7f, -0.1f, -1.5f}, 0.9f, -0.15f, 0.9f, false},
        {{2.f, -0.15f, -1.25f}, 2.2f, 0.45f, 0.6f, false},
    };
    SceneMaterial teal = material(glm::vec3(0.1f, 0.75f, 0.7f), glm::vec3(1.f), 90.f, glm::vec3(0.15f));
    SceneMaterial violet = material(glm::vec3(0.55f, 0.25f, 0.85f), glm::vec3(1.f), 90.f, glm::vec3(0.15f));
    for (const Crystal &c : cluster) {
        scene.add([](const glm::vec3 &p) { return Sdf::crystal(p - glm::vec3(0.f, 0.45f, 0.f), 0.16f, 0.35f, 0.2f); },
                  c.teal ? teal : violet, placement(c.position + glm::vec3(0.f, -0.5f, 0.f), c.yaw, c.tilt, c.scale));
    }
    scene.add([](const glm::vec3 &p) {
        float bumps = 0.04f * std::sin(3.1f * p.x) * std::sin(2.7f * p.z) + 0.02f * std::sin(7.3f * p.x + 1.3f) * std::sin(6.1f * p.z);
        return (p.y + 0.5f - bumps) * 0.8f;
    }, material(glm::vec3(0.18f, 0.16f, 0.2f), glm::vec3(0.1f), 8.f));
}

}

namespace SdfLibrary {

bool append(const std::string &name, const SdfLibraryParams &params, SdfScene &scene) {
    static const std::map<std::string, std::function<void(const SdfLibraryParams &, SdfScene &)>> builders = {
        {"blend", blend},
        {"csg", csg},
        {"shapes", shapes},
        {"repeat", repeat},
        {"crystals", crystals},
    };
    auto builder = builders.find(name);
    if (builder == builders.end()) {
        std::cerr << "Unknown SDF library scene \"" << name << "\"" << std::endl;
        return false;
    }
    builder->second(params, scene);
    return true;
}

}
