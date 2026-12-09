#include <QCoreApplication>
#include <QCommandLineParser>
#include <QImage>
#include <QDir>
#include <QFileInfo>

#include <iostream>
#include "utils/rendersettings.h"
#include "utils/sceneparser.h"
#include "raytracer/raytracescene.h"
#include "render/renderpipeline.h"

namespace {

void printReport(const RenderReport &report) {
    std::cout << "Render time: " << report.milliseconds << " ms" << std::endl;
    if (report.marched) {
        std::cout << "Marched rays: " << report.marchRays << ", average steps per ray: " << report.averageMarchSteps << std::endl;
    }
}

}

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument("config", "Path of the config file.");
    parser.process(a);

    auto positionalArgs = parser.positionalArguments();
    if (positionalArgs.size() != 1) {
        std::cerr << "Not enough arguments. Please provide a path to a config file (.ini) as a command-line argument." << std::endl;
        return 1;
    }

    RenderSettings settings;
    if (!RenderSettings::load(positionalArgs[0], settings)) {
        return 1;
    }

    RenderData metaData;
    if (!SceneParser::parse(settings.scenePath.toStdString(), metaData)) {
        std::cerr << "Error loading scene: \"" << settings.scenePath.toStdString() << "\"" << std::endl;
        return 1;
    }

    QImage image(settings.width, settings.height, QImage::Format_RGBX8888);
    image.fill(Qt::black);
    RGBA *data = reinterpret_cast<RGBA *>(image.bits());

    RayTraceScene rtScene{settings.width, settings.height, metaData};
    RenderPipeline pipeline(settings);
    RenderReport report;
    if (!pipeline.render(rtScene, data, report)) {
        return 1;
    }
    printReport(report);

    QDir().mkpath(QFileInfo(settings.outputPath).absolutePath());
    if (image.save(settings.outputPath) || image.save(settings.outputPath, "PNG")) {
        std::cout << "Saved rendered image to \"" << settings.outputPath.toStdString() << "\"" << std::endl;
        return 0;
    }
    std::cerr << "Error: failed to save image to \"" << settings.outputPath.toStdString() << "\"" << std::endl;
    return 1;
}
