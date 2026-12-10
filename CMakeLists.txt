cmake_minimum_required(VERSION 3.20)
project(raytracer LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# libjpeg is optional: the farm image (farm-example) has none, and the farm
# programs only need PNG (LodePNG, bundled). JPEG output and the tests need it.
find_package(JPEG)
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
    src/geometry/surface_offset.cpp src/geometry/aabb.cpp src/geometry/mesh.cpp src/mesh/primitives.cpp src/mesh/obj_mesh_loader.cpp src/scenes/demo_scene.cpp src/scenes/demo_view.cpp
    src/image/image.cpp src/material/flat_shader.cpp src/material/lambert_shader.cpp src/material/reflective_material.cpp src/scene/scene.cpp
    src/render/camera.cpp src/render/tracer.cpp src/render/sequential_render.cpp src/render/parallel_render.cpp src/render/sampler.cpp src/render/centre_sampler.cpp src/render/grid_sampler.cpp src/render/tile_render.cpp src/output/png_saver.cpp)
target_include_directories(raytracer_core PUBLIC src)
find_package(Threads REQUIRED)
target_link_libraries(raytracer_core PRIVATE lodepng PUBLIC Threads::Threads)
if(JPEG_FOUND)
    add_library(raytracer_jpeg src/output/jpeg_saver.cpp)
    target_link_libraries(raytracer_jpeg PUBLIC raytracer_core JPEG::JPEG)
    target_compile_definitions(raytracer_jpeg PUBLIC RAYTRACER_HAS_JPEG)
endif()
if(MSVC)
    target_compile_options(raytracer_core PRIVATE /W4)
else()
    target_compile_options(raytracer_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
# The render farm (ADR 0012): the protocol and scheduler are portable; the
# sockets, controller and worker use POSIX and build in the dev container.
add_library(raytracer_distributed
    src/distributed/checksum.cpp src/distributed/pixel_codec.cpp src/distributed/tile_result.cpp
    src/distributed/protocol.cpp src/distributed/message_reader.cpp
    src/distributed/tile_scheduler.cpp src/distributed/tile_canvas.cpp src/distributed/job_renderer.cpp
    src/distributed/controller_session.cpp src/distributed/controller.cpp src/distributed/worker.cpp)
target_link_libraries(raytracer_distributed PUBLIC raytracer_core)
if(MSVC)
    target_compile_options(raytracer_distributed PRIVATE /W4)
else()
    target_compile_options(raytracer_distributed PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(NOT WIN32)
    add_library(raytracer_farm src/net/tcp.cpp src/net/tcp_peer_server.cpp)
    target_include_directories(raytracer_farm PUBLIC src)
    target_link_libraries(raytracer_farm PUBLIC raytracer_distributed)
    target_compile_options(raytracer_farm PRIVATE -Wall -Wextra -Wpedantic)
    add_executable(raytracer_controller src/apps/controller_main.cpp)
    target_link_libraries(raytracer_controller PRIVATE raytracer_farm)
    if(TARGET raytracer_jpeg)
        target_link_libraries(raytracer_controller PRIVATE raytracer_jpeg)
    endif()
    add_executable(raytracer_worker src/apps/worker_main.cpp)
    target_link_libraries(raytracer_worker PRIVATE raytracer_farm)
endif()
add_executable(raytracer src/main.cpp)
target_link_libraries(raytracer PRIVATE raytracer_core)
if(TARGET raytracer_jpeg)
    target_link_libraries(raytracer PRIVATE raytracer_jpeg)
endif()
include(CTest)
option(RAYTRACER_FETCH_CATCH2 "Fetch Catch2 v3 if not installed" ON)
if(BUILD_TESTING)
    find_package(PNG REQUIRED)
    add_subdirectory(tests)
endif()
