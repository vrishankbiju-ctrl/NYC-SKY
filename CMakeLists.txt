cmake_minimum_required(VERSION 3.16)

# Sets project name
project(nyc_sky LANGUAGES CXX C)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Sets C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Specifies required Qt components
find_package(Qt6 REQUIRED COMPONENTS Core)
find_package(Qt6 REQUIRED COMPONENTS Gui)
find_package(Qt6 REQUIRED COMPONENTS OpenGL)
find_package(Qt6 REQUIRED COMPONENTS OpenGLWidgets)
find_package(Qt6 REQUIRED COMPONENTS Xml)
find_package(OpenGL REQUIRED)

# Allows you to include files from within those directories, without prefixing their filepaths
include_directories(src ${CMAKE_CURRENT_SOURCE_DIR})

# Specifies .cpp and .h files to be passed to the compiler
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/rendering/InstanceRenderer.cpp
    src/rendering/InstanceRenderer.h
    src/rendering/PhongShader.cpp
    src/rendering/PhongShader.h
    src/rendering/RenderBenchmark.cpp
    src/rendering/RenderBenchmark.h
    src/rendering/TextureManager.cpp
    src/rendering/TextureManager.h
    src/rendering/TextureRenderer.cpp
    src/rendering/TextureRenderer.h
    src/particles/ParticleConfigReader.cpp
    src/particles/ParticleConfigReader.h
    src/particles/ParticleRenderer.cpp
    src/particles/ParticleRenderer.h
    src/particles/ParticleSystem.cpp
    src/particles/ParticleSystem.h
    src/shapes/GPUMesh.cpp
    src/shapes/GPUMesh.h


    src/terrain/Terrain.cpp
    src/terrain/Terrain.h
    src/realtime.cpp
    src/realtime_scene.cpp
    src/realtime_input.cpp
    src/realtime_actions.cpp
    src/realtime_capture.cpp
    src/mainwindow.cpp
    src/settings.cpp
    src/utils/scenefilereader.cpp
    src/utils/sceneparser.cpp
    src/utils/mesh.cpp
    src/utils/shader.cpp
    src/postprocess/postprocessor.cpp
    src/postprocess/bloom.cpp
    src/postprocess/atmosphere.cpp
    src/postprocess/colorgrading.cpp
    src/postprocess/tonemap.cpp
    src/sky/sky.cpp
    src/camera/camera.cpp
    src/city/city.cpp
    src/city/buildingmesh.cpp
    src/city/rooftop.cpp
    src/city/beaconlights.cpp
    src/city/citybox.cpp
    src/city/citydata.cpp
    src/city/triangulate.cpp
    src/roads/roaddata.cpp
    src/roads/roadmesh.cpp
    src/roads/roads.cpp
    src/shapes/Shape.cpp
    src/shapes/ShapeManager.cpp
    src/shapes/Cube.cpp
    src/shapes/Sphere.cpp
    src/shapes/Cone.cpp
    src/shapes/Cylinder.cpp

    src/mainwindow.h
    src/realtime.h
    src/realtimeconfig.h
    src/settings.h
    src/utils/scenedata.h
    src/utils/scenefilereader.h
    src/utils/sceneparser.h
    src/utils/shaderloader.h
    src/utils/mesh.h
    src/utils/shader.h
    src/postprocess/postprocessor.h
    src/postprocess/bloom.h
    src/postprocess/atmosphere.h
    src/postprocess/colorgrading.h
    src/postprocess/tonemap.h
    src/sky/sky.h
    src/camera/camera.h
    src/camera/camerapath.h
    src/city/city.h
    src/city/buildingmesh.h
    src/city/rooftop.h
    src/city/beaconlights.h
    src/city/citybox.h
    src/city/cityconfig.h
    src/city/citydata.h
    src/city/triangulate.h
    src/roads/roadconfig.h
    src/roads/roaddata.h
    src/roads/roadmesh.h
    src/roads/roads.h
    src/shapes/Shape.h
    src/shapes/ShapeManager.h
    src/shapes/Cube.h
    src/shapes/Sphere.h
    src/shapes/Cone.h
    src/shapes/Cylinder.h
    src/utils/aspectratiowidget/aspectratiowidget.hpp
)

# GLM: this creates its library and allows you to `#include "glm/..."`
add_subdirectory(glm)

# GLEW: this creates its library and allows you to `#include "GL/glew.h"`
add_library(StaticGLEW STATIC glew/src/glew.c)
target_include_directories(${PROJECT_NAME} PRIVATE glew/include)
target_include_directories(StaticGLEW PRIVATE glew/include)

# Specifies libraries to be linked (Qt components, glew, etc)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt::Core
    Qt::Gui
    Qt::OpenGL
    Qt::OpenGLWidgets
    Qt::Xml
    StaticGLEW
    glm
    OpenGL::GL
)

# Specifies other files
qt6_add_resources(${PROJECT_NAME} "Resources"
    PREFIX
        "/"
    FILES
        resources/shaders/terrain.vert
        resources/shaders/terrain.frag
        resources/city/elevation.bin
        resources/city/landcover.png
        resources/city/pavement_albedo.png
        resources/city/pavement_normal.png
        resources/city/terrain_sources.json
        resources/shaders/surface.vert
        resources/shaders/surface.frag
        resources/shaders/city_snow.vert
        resources/shaders/particle.vert
        resources/shaders/particle.frag
        scenefiles/textures/scroll_water.png
        scenefiles/textures/normal_ripples.png
        resources/shaders/default.frag
        resources/shaders/default.vert
        resources/shaders/fullscreen.vert
        resources/shaders/bloom_bright.frag
        resources/shaders/bloom_blur.frag
        resources/shaders/atmosphere.frag
        resources/shaders/bloom_combine.frag
        resources/shaders/color_grade.frag
        resources/shaders/city.vert
        resources/shaders/beacon.vert
        resources/shaders/beacon.frag
        resources/shaders/city.frag
        resources/shaders/sky.frag
        resources/shaders/tonemap.frag
        resources/city/manhattan.bin
        resources/shaders/road.vert
        resources/shaders/road.frag
        resources/city/roads.bin
)

# Geographic water data is optional until the offline bake has run.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/city/water_mask.png")
    qt6_add_resources(${PROJECT_NAME} "WaterMask" PREFIX "/" FILES resources/city/water_mask.png)
endif()

# GLEW: this provides support for Windows (including 64-bit)
if (WIN32)
  add_compile_definitions(GLEW_STATIC)
  target_link_libraries(${PROJECT_NAME} PRIVATE
    opengl32
    glu32
  )
endif()

# Set this flag to silence warnings on Windows
if (MSVC OR MSYS OR MINGW)
  set(CMAKE_CXX_FLAGS "-Wno-volatile")
endif()
# Set this flag to silence warnings on MacOS
if (APPLE)
  set(CMAKE_CXX_FLAGS "-Wno-deprecated-volatile")
endif()

# Standalone CPU particle tests (no OpenGL context required at runtime).
include(CTest)
if(BUILD_TESTING)
    add_executable(particle_system_test tests/particle_system_test.cpp src/particles/ParticleSystem.cpp)
    target_link_libraries(particle_system_test PRIVATE glm)
    set_target_properties(particle_system_test PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    add_test(NAME particle_system_cpu COMMAND particle_system_test)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/city/terrain_imagery.png")
    qt6_add_resources(${PROJECT_NAME} "TerrainImagery" PREFIX "/" FILES resources/city/terrain_imagery.png)
endif()
