#pragma once

#include <string>

class SdfScene;

struct SdfLibraryParams {
    float smoothness = 0.3f;
    float period = 2.f;
};

namespace SdfLibrary {
    bool append(const std::string &name, const SdfLibraryParams &params, SdfScene &scene);
}
