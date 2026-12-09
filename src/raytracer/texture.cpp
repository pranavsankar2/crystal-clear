#include "texture.h"
#include "utils/mippalette.h"

#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>

namespace {

const glm::vec3 &texel(const TextureLevel &tex, int col, int row) {
    int c = col % tex.width;
    int r = row % tex.height;
    return tex.texels[static_cast<size_t>(r < 0 ? r + tex.height : r) * tex.width + (c < 0 ? c + tex.width : c)];
}

glm::vec3 nearest(const TextureLevel &tex, const glm::vec2 &st) {
    return texel(tex, static_cast<int>(st.x * tex.width) % tex.width, static_cast<int>(st.y * tex.height) % tex.height);
}

glm::vec3 bilinear(const TextureLevel &tex, const glm::vec2 &st) {
    float x = st.x * tex.width - 0.5f;
    float y = st.y * tex.height - 0.5f;
    int col = static_cast<int>(std::floor(x));
    int row = static_cast<int>(std::floor(y));
    float fx = x - col;
    float fy = y - row;
    glm::vec3 top = (1.f - fx) * texel(tex, col, row) + fx * texel(tex, col + 1, row);
    glm::vec3 bottom = (1.f - fx) * texel(tex, col, row + 1) + fx * texel(tex, col + 1, row + 1);
    return (1.f - fy) * top + fy * bottom;
}

std::vector<glm::vec3> filterAxis(const std::vector<glm::vec3> &source, int length, int count, int stride, int lineStride,
                                  int outLength, int outStride, int outLineStride, float factor) {
    std::vector<glm::vec3> result(static_cast<size_t>(outLength) * count);
    float radius = std::max(1.f, factor);
    for (int line = 0; line < count; line++) {
        for (int out = 0; out < outLength; out++) {
            float center = (out + 0.5f) * factor - 0.5f;
            int first = std::max(0, static_cast<int>(std::ceil(center - radius)));
            int last = std::min(length - 1, static_cast<int>(std::floor(center + radius)));
            glm::vec3 sum(0.f);
            float weightSum = 0.f;
            for (int i = first; i <= last; i++) {
                float weight = std::max(0.f, 1.f - std::abs(i - center) / radius);
                sum += weight * source[line * lineStride + i * stride];
                weightSum += weight;
            }
            result[static_cast<size_t>(line) * outLineStride + out * outStride] = weightSum > 0.f ? sum / weightSum : glm::vec3(0.f);
        }
    }
    return result;
}

TextureLevel downsample(const TextureLevel &source, float factor) {
    int width = static_cast<int>(source.width / factor);
    int height = static_cast<int>(source.height / factor);
    std::vector<glm::vec3> rows = filterAxis(source.texels, source.width, source.height, 1, source.width, width, 1, width, factor);
    return {width, height, filterAxis(rows, source.height, width, width, 1, height, width, 1, factor)};
}

}

MipMap::MipMap(const Image &image) {
    TextureLevel base{image.width, image.height, std::vector<glm::vec3>(static_cast<size_t>(image.width) * image.height)};
    for (size_t i = 0; i < base.texels.size(); i++) {
        base.texels[i] = glm::vec3(image.data[i].r, image.data[i].g, image.data[i].b) / 255.f;
    }
    m_levels.push_back(std::move(base));
    for (float factor = 2.f; m_levels.front().width / factor >= 1.f && m_levels.front().height / factor >= 1.f; factor *= 2.f) {
        m_levels.push_back(downsample(m_levels.front(), factor));
    }
}

int MipMap::levelCount() const {
    return static_cast<int>(m_levels.size());
}

const TextureLevel &MipMap::level(int index) const {
    return m_levels[std::clamp(index, 0, levelCount() - 1)];
}

glm::vec3 MipMap::lookup(const glm::vec2 &st, int index, TextureFilterType filter, bool debugColors) const {
    if (debugColors) {
        const QColor &color = mipPalette[std::clamp(index, 0, static_cast<int>(mipPalette.size()) - 1)];
        return glm::vec3(color.red(), color.green(), color.blue()) / 255.f;
    }
    return filter == TextureFilterType::Nearest ? nearest(level(index), st) : bilinear(level(index), st);
}

glm::vec3 MipMap::sample(const glm::vec2 &st, float level, TextureFilterType filter, bool debugColors) const {
    if (filter != TextureFilterType::Trilinear) {
        return lookup(st, static_cast<int>(std::ceil(level)), filter, debugColors);
    }
    int lower = static_cast<int>(std::floor(level));
    int upper = std::min(lower + 1, levelCount() - 1);
    float weight = level - lower;
    return (1.f - weight) * lookup(st, lower, filter, debugColors) + weight * lookup(st, upper, filter, debugColors);
}

namespace TextureMapping {

glm::vec2 uv(PrimitiveType type, const glm::vec3 &p, const glm::vec3 &n) {
    float theta = std::atan2(p.z, p.x);
    float u = theta < 0.f ? -theta / (2.f * glm::pi<float>()) : 1.f - theta / (2.f * glm::pi<float>());
    if (type == PrimitiveType::PRIMITIVE_SPHERE) {
        return glm::vec2(u, std::asin(std::clamp(2.f * p.y, -1.f, 1.f)) / glm::pi<float>() + 0.5f);
    }
    if (type != PrimitiveType::PRIMITIVE_CUBE && std::abs(n.y) < 0.5f) {
        return glm::vec2(u, p.y + 0.5f);
    }
    if (std::abs(n.x) > 0.5f) {
        return glm::vec2(n.x > 0.f ? 0.5f - p.z : p.z + 0.5f, p.y + 0.5f);
    }
    if (std::abs(n.y) > 0.5f) {
        return glm::vec2(p.x + 0.5f, n.y > 0.f ? 0.5f - p.z : p.z + 0.5f);
    }
    return glm::vec2(n.z > 0.f ? p.x + 0.5f : 0.5f - p.x, p.y + 0.5f);
}

glm::mat2x3 gradient(PrimitiveType type, const glm::vec3 &p, const glm::vec3 &n) {
    glm::vec3 angular = glm::vec3(p.z, 0.f, -p.x) / (2.f * glm::pi<float>() * std::max(p.x * p.x + p.z * p.z, 1e-8f));
    if (type == PrimitiveType::PRIMITIVE_SPHERE) {
        return glm::mat2x3(angular, glm::vec3(0.f, 2.f / (glm::pi<float>() * std::sqrt(std::max(1.f - 4.f * p.y * p.y, 1e-6f))), 0.f));
    }
    if (type != PrimitiveType::PRIMITIVE_CUBE && std::abs(n.y) < 0.5f) {
        return glm::mat2x3(angular, glm::vec3(0.f, 1.f, 0.f));
    }
    if (std::abs(n.x) > 0.5f) {
        return glm::mat2x3(glm::vec3(0.f, 0.f, 1.f), glm::vec3(0.f, 1.f, 0.f));
    }
    if (std::abs(n.y) > 0.5f) {
        return glm::mat2x3(glm::vec3(1.f, 0.f, 0.f), glm::vec3(0.f, 0.f, 1.f));
    }
    return glm::mat2x3(glm::vec3(1.f, 0.f, 0.f), glm::vec3(0.f, 1.f, 0.f));
}

}
