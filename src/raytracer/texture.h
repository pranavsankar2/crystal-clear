#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "utils/scenedata.h"
#include "utils/imagereader.h"
#include "utils/ini_utils.h"

struct TextureLevel {
    int width;
    int height;
    std::vector<glm::vec3> texels;
};

class MipMap {
public:
    explicit MipMap(const Image &image);

    int levelCount() const;
    const TextureLevel &level(int index) const;
    glm::vec3 sample(const glm::vec2 &st, float level, TextureFilterType filter, bool debugColors) const;

private:
    glm::vec3 lookup(const glm::vec2 &st, int level, TextureFilterType filter, bool debugColors) const;

    std::vector<TextureLevel> m_levels;
};

namespace TextureMapping {
    glm::vec2 uv(PrimitiveType type, const glm::vec3 &p, const glm::vec3 &n);
    glm::mat2x3 gradient(PrimitiveType type, const glm::vec3 &p, const glm::vec3 &n);
}
