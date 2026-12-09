cmake_minimum_required(VERSION 3.16)

# Sets project name
project(projects_ray LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Sets C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specifies required Qt components
find_package(Qt6 REQUIRED COMPONENTS Concurrent)
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Gui)
find_package(Qt6 REQUIRED COMPONENTS Xml)

# Allows you to include files from within those directories, without prefixing their filepaths
include_directories(src)

add_definitions(-DGLM_FORCE_SWIZZLE)

# Specifies .cpp and .h files to be passed to the compiler
add_executable(${PROJECT_NAME}
  src/main.cpp

  src/camera/camera.h src/camera/camera.cpp

  src/raytracer/raytracer.h src/raytracer/raytracer.cpp
  src/raytracer/raytracescene.h src/raytracer/raytracescene.cpp
  src/raytracer/intersect.h src/raytracer/intersect.cpp
  src/raytracer/lighting.h src/raytracer/lighting.cpp
  src/raytracer/texture.h src/raytracer/texture.cpp
  src/raytracer/sampling.h src/raytracer/sampling.cpp

  src/render/ray.h
  src/render/surfacehit.h
  src/render/intersector.h
  src/render/objectintersect.h src/render/objectintersect.cpp
  src/render/analyticintersector.h src/render/analyticintersector.cpp
  src/render/renderpipeline.h src/render/renderpipeline.cpp

  src/sdf/sdf.h src/sdf/sdf.cpp
  src/sdf/sdfscene.h src/sdf/sdfscene.cpp
  src/sdf/sdflibrary.h src/sdf/sdflibrary.cpp

  src/mesh/objloader.h src/mesh/objloader.cpp
  src/mesh/trianglemesh.h src/mesh/trianglemesh.cpp

  src/march/marchstats.h
  src/march/marcher.h src/march/marcher.cpp
  src/march/marchintersector.h src/march/marchintersector.cpp

  src/utils/rgba.h
  src/utils/mippalette.h
  src/utils/scenedata.h
  src/utils/scenefilereader.h src/utils/scenefilereader.cpp
  src/utils/sceneparser.h src/utils/sceneparser.cpp
  src/utils/imagereader.h src/utils/imagereader.cpp
  src/utils/ini_utils.h src/utils/ini_utils.cpp
  src/utils/rendersettings.h src/utils/rendersettings.cpp
)

# GLM: this creates its library and allows you to `#include "glm/..."`
add_subdirectory(glm)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt::Concurrent
    Qt::Core
    Qt::Gui
    Qt::Xml
)

# Set this flag to silence warnings on Windows
if (MSVC OR MSYS OR MINGW)
  set(CMAKE_CXX_FLAGS "-Wno-volatile")
endif()

# Set this flag to silence warnings on MacOS
if (APPLE)
  set(CMAKE_CXX_FLAGS "-Wno-deprecated-volatile")
endif()
