#pragma once

#include <string>
#include <QString>
#include "raytracer/raytracer.h"
#include "march/marcher.h"
#include "sdf/sdflibrary.h"

struct RenderSettings {
    QString scenePath;
    QString outputPath;
    int width = 0;
    int height = 0;

    RayTracer::Config tracer;

    bool rayMarch = false;
    MarchSettings march;
    std::string sdfLibrary;
    SdfLibraryParams sdfParams;

    static bool load(const QString &iniPath, RenderSettings &settings);
};
