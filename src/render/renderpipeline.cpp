#include "renderpipeline.h"
#include "analyticintersector.h"
#include "march/marchintersector.h"
#include "raytracer/raytracescene.h"
#include "sdf/sdfscene.h"

#include <chrono>
#include <iostream>

RenderPipeline::RenderPipeline(const RenderSettings &settings) :
    m_settings(settings)
{}

bool RenderPipeline::render(const RayTraceScene &scene, RGBA *imageData, RenderReport &report) const {
    SdfScene sdfScene;
    std::unique_ptr<Intersector> intersector;
    const MarchIntersector *marcher = nullptr;
    if (m_settings.rayMarch) {
        sdfScene.addObjects(scene.getObjects());
        if (!m_settings.sdfLibrary.empty() && !SdfLibrary::append(m_settings.sdfLibrary, m_settings.sdfParams, sdfScene)) {
            return false;
        }
        auto march = std::make_unique<MarchIntersector>(sdfScene, m_settings.march, scene.objectPointers(true));
        marcher = march.get();
        intersector = std::move(march);
    } else {
        if (!m_settings.sdfLibrary.empty()) {
            std::cerr << "Warning: SDF library shapes are only drawn when ray marching is enabled." << std::endl;
        }
        intersector = std::make_unique<AnalyticIntersector>(scene.objectPointers(false));
    }

    RayTracer raytracer(m_settings.tracer);
    auto start = std::chrono::steady_clock::now();
    raytracer.render(imageData, RayTracer::Context{scene, *intersector});
    auto end = std::chrono::steady_clock::now();

    report.milliseconds = std::chrono::duration<double, std::milli>(end - start).count();
    report.marched = marcher != nullptr;
    if (marcher) {
        report.averageMarchSteps = marcher->stats().averageSteps();
        report.marchRays = marcher->stats().rays.load();
    }
    return true;
}
