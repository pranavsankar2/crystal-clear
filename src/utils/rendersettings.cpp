#include "rendersettings.h"

#include <QSettings>
#include <iostream>

namespace {

float readFloat(const QSettings &ini, const QString &key, float fallback) {
    return ini.contains(key) ? ini.value(key).toFloat() : fallback;
}

int readInt(const QSettings &ini, const QString &key, int fallback) {
    return ini.contains(key) ? ini.value(key).toInt() : fallback;
}

MarchMethod marchMethodFromString(const QString &name) {
    return name == "fixed" ? MarchMethod::FixedStep : MarchMethod::SphereTracing;
}

void loadTracer(const QSettings &ini, RayTracer::Config &config) {
    config.enableShadow = ini.value("Feature/shadows").toBool();
    config.enableReflection = ini.value("Feature/reflect").toBool();
    config.enableRefraction = ini.value("Feature/refract").toBool();
    config.enableTextureMap = ini.value("Feature/texture").toBool();
    if (config.enableTextureMap) {
        config.textureFilterType = IniUtils::textureFilterTypeFromString(ini.value("Feature/texture-filter").toString());
    }
    config.enableParallelism = ini.value("Feature/parallel").toBool();
    config.enableSuperSample = ini.value("Feature/super-sample").toBool();
    config.samplesPerPixel = readInt(ini, "Settings/samples-per-pixel", config.samplesPerPixel);
    if (ini.contains("Settings/super-sampler-pattern")) {
        config.superSamplerPattern = IniUtils::superSamplerPatternFromString(ini.value("Settings/super-sampler-pattern").toString());
    }
    config.enableAcceleration = ini.value("Feature/acceleration").toBool();
    config.enableDepthOfField = ini.value("Feature/depthoffield").toBool();
    config.maxRecursiveDepth = readInt(ini, "Settings/maximum-recursive-depth", config.maxRecursiveDepth);
    config.onlyRenderNormals = ini.value("Settings/only-render-normals").toBool();
    config.enableMipMapping = ini.value("Feature/mipmapping").toBool();
    config.mipDebugColors = ini.value("Feature/mip-debug-colors").toBool();
}

void loadMarch(const QSettings &ini, RenderSettings &settings) {
    settings.rayMarch = ini.value("Feature/raymarch").toBool();
    MarchSettings &march = settings.march;
    march.method = marchMethodFromString(ini.value("RayMarch/method", "sphere").toString());
    march.stepSize = readFloat(ini, "RayMarch/step-size", march.stepSize);
    march.epsilon = readFloat(ini, "RayMarch/epsilon", march.epsilon);
    march.maxDistance = readFloat(ini, "RayMarch/max-distance", march.maxDistance);
    march.maxSteps = readInt(ini, "RayMarch/max-steps", march.maxSteps);
    march.refinementSteps = readInt(ini, "RayMarch/refinement-steps", march.refinementSteps);
    march.relaxation = readFloat(ini, "RayMarch/relaxation", march.relaxation);
    settings.sdfLibrary = ini.value("RayMarch/library").toString().toStdString();
    settings.sdfParams.smoothness = readFloat(ini, "RayMarch/smoothness", settings.sdfParams.smoothness);
    settings.sdfParams.period = readFloat(ini, "RayMarch/period", settings.sdfParams.period);
}

}

bool RenderSettings::load(const QString &iniPath, RenderSettings &settings) {
    QSettings ini(iniPath, QSettings::IniFormat);
    if (ini.status() != QSettings::NoError || !ini.contains("IO/scene")) {
        std::cerr << "Could not read config \"" << iniPath.toStdString() << "\"" << std::endl;
        return false;
    }
    settings.scenePath = ini.value("IO/scene").toString();
    settings.outputPath = ini.value("IO/output").toString();
    settings.width = ini.value("Canvas/width").toInt();
    settings.height = ini.value("Canvas/height").toInt();
    loadTracer(ini, settings.tracer);
    loadMarch(ini, settings);
    if (settings.tracer.textureFilterType == TextureFilterType::Trilinear && !settings.tracer.enableMipMapping) {
        std::cerr << "Error: Trilinear filtering requires mip-mapping." << std::endl;
        return false;
    }
    return true;
}
