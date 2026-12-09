#include "raytracescene.h"
#include "utils/sceneparser.h"
#include "utils/imagereader.h"

#include <unordered_map>

namespace {

std::shared_ptr<const TriangleMesh> loadMesh(const std::string &path, std::unordered_map<std::string, std::shared_ptr<const TriangleMesh>> &cache) {
    auto cached = cache.find(path);
    if (cached != cache.end()) {
        return cached->second;
    }
    MeshData data;
    std::shared_ptr<const TriangleMesh> mesh;
    if (ObjLoader::load(path, data)) {
        mesh = std::make_shared<const TriangleMesh>(std::move(data));
    }
    cache.emplace(path, mesh);
    return mesh;
}

}

RayTraceScene::RayTraceScene(int width, int height, const RenderData &metaData) :
    m_width(width),
    m_height(height),
    m_globalData(metaData.globalData),
    m_camera(metaData.cameraData, width, height),
    m_lights(metaData.lights)
{
    std::unordered_map<std::string, std::shared_ptr<const MipMap>> textures;
    std::unordered_map<std::string, std::shared_ptr<const TriangleMesh>> meshes;
    m_objects.reserve(metaData.shapes.size());
    for (const RenderShapeData &shape : metaData.shapes) {
        glm::mat4 inverseCtm = glm::inverse(shape.ctm);
        glm::mat3 normalMatrix = glm::transpose(glm::mat3(inverseCtm));
        m_objects.push_back(SceneObject{shape.primitive, shape.ctm, inverseCtm, normalMatrix});
        if (shape.primitive.type == PrimitiveType::PRIMITIVE_MESH) {
            m_objects.back().mesh = loadMesh(shape.primitive.meshfile, meshes);
        }
        const SceneFileMap &map = shape.primitive.material.textureMap;
        if (!map.isUsed) {
            continue;
        }
        auto cached = textures.find(map.filename);
        if (cached == textures.end()) {
            std::shared_ptr<const MipMap> mipmap;
            if (Image *image = loadImageFromFile(map.filename)) {
                mipmap = std::make_shared<const MipMap>(*image);
                delete[] image->data;
                delete image;
            }
            cached = textures.emplace(map.filename, mipmap).first;
        }
        m_objects.back().texture = cached->second;
    }
}

const int& RayTraceScene::width() const {
    return m_width;
}

const int& RayTraceScene::height() const {
    return m_height;
}

const SceneGlobalData& RayTraceScene::getGlobalData() const {
    return m_globalData;
}

const Camera& RayTraceScene::getCamera() const {
    return m_camera;
}

const std::vector<SceneObject>& RayTraceScene::getObjects() const {
    return m_objects;
}

const std::vector<SceneLightData>& RayTraceScene::getLights() const {
    return m_lights;
}

std::vector<const SceneObject *> RayTraceScene::objectPointers(bool meshesOnly) const {
    std::vector<const SceneObject *> pointers;
    for (const SceneObject &object : m_objects) {
        if (!meshesOnly || object.mesh) {
            pointers.push_back(&object);
        }
    }
    return pointers;
}
