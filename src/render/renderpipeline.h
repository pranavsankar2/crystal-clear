#pragma once

#include <memory>
#include "utils/rendersettings.h"
#include "utils/rgba.h"

class RayTraceScene;

struct RenderReport {
    double milliseconds = 0.0;
    bool marched = false;
    double averageMarchSteps = 0.0;
    unsigned long long marchRays = 0;
};

class RenderPipeline {
public:
    explicit RenderPipeline(const RenderSettings &settings);

    bool render(const RayTraceScene &scene, RGBA *imageData, RenderReport &report) const;

private:

    const RenderSettings &m_settings;
};
