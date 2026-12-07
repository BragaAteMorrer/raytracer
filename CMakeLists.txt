cmake_minimum_required(VERSION 3.20)
project(raytracer LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(JPEG REQUIRED)
add_library(lodepng STATIC
    third_party/lodepng/lodepng.cpp
)
target_include_directories(lodepng PUBLIC
    third_party/lodepng
)

add_library(raytracer_core
    src/background/solid_background.cpp
    src/colour/colour.cpp
    src/light/light.cpp
    src/math/vector.cpp src/math/transform.cpp src/geometry/sphere.cpp src/geometry/plane.cpp src/geometry/triangle.cpp
    src/geometry/surface_offset.cpp src/geometry/aabb.cpp src/geometry/mesh.cpp src/mesh/primitives.cpp src/mesh/obj_mesh_loader.cpp src/scenes/demo_scene.cpp
    src/image/image.cpp src/material/flat_shader.cpp src/material/lambert_shader.cpp src/material/reflective_material.cpp src/scene/scene.cpp
    src/render/camera.cpp src/render/tracer.cpp src/render/sequential_render.cpp src/render/parallel_render.cpp src/render/sampler.cpp src/render/centre_sampler.cpp src/render/grid_sampler.cpp src/output/png_saver.cpp src/output/jpeg_saver.cpp)
target_include_directories(raytracer_core PUBLIC src)
find_package(Threads REQUIRED)
target_link_libraries(raytracer_core PRIVATE lodepng PUBLIC JPEG::JPEG Threads::Threads)
if(MSVC)
    target_compile_options(raytracer_core PRIVATE /W4)
else()
    target_compile_options(raytracer_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(raytracer src/main.cpp)
target_link_libraries(raytracer PRIVATE raytracer_core)
include(CTest)
option(RAYTRACER_FETCH_CATCH2 "Fetch Catch2 v3 if not installed" ON)
if(BUILD_TESTING)
    find_package(PNG REQUIRED)
    add_subdirectory(tests)
endif()
