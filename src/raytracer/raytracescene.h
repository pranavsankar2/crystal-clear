#pragma once

#include <memory>
#include <vector>
#include "utils/scenedata.h"
#include "utils/sceneparser.h"
#include "texture.h"
#include "camera/camera.h"
#include "mesh/trianglemesh.h"

struct SceneObject {
    ScenePrimitive primitive;
    glm::mat4 ctm;
    glm::mat4 inverseCtm;
    glm::mat3 normalMatrix;
    std::shared_ptr<const MipMap> texture;
    std::shared_ptr<const TriangleMesh> mesh;
};

class RayTraceScene
{
public:
    RayTraceScene(int width, int height, const RenderData &metaData);

    const int& width() const;
    const int& height() const;
    const SceneGlobalData& getGlobalData() const;
    const Camera& getCamera() const;
    const std::vector<SceneObject>& getObjects() const;
    const std::vector<SceneLightData>& getLights() const;
    std::vector<const SceneObject *> objectPointers(bool meshesOnly) const;

private:
    int m_width;
    int m_height;
    SceneGlobalData m_globalData;
    Camera m_camera;
    std::vector<SceneObject> m_objects;
    std::vector<SceneLightData> m_lights;
};
