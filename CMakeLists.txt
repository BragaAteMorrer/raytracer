cmake_minimum_required(VERSION 3.20)
project(raytracer LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(JPEG REQUIRED)
find_package(nlohmann_json 3 REQUIRED)
find_package(OpenSSL REQUIRED)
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

add_library(raytracer_distributed src/distributed/scene.cpp)
target_link_libraries(raytracer_distributed PUBLIC raytracer_core nlohmann_json::nlohmann_json PRIVATE lodepng)
if(BUILD_TESTING)
  add_executable(rfc_scene_test tests/distributed/test_scene.cpp)
  target_link_libraries(rfc_scene_test PRIVATE raytracer_distributed)
  add_test(NAME rfc_scene_test COMMAND rfc_scene_test)
endif()

target_sources(raytracer_distributed PRIVATE src/network/tcp.cpp)
if(BUILD_TESTING)
  add_executable(rfc_protocol_test tests/distributed/test_protocol.cpp)
  target_link_libraries(rfc_protocol_test PRIVATE raytracer_distributed)
  add_test(NAME rfc_protocol_test COMMAND rfc_protocol_test)
endif()

target_sources(raytracer_distributed PRIVATE src/scheduler/scheduler.cpp src/report/run_report.cpp)
target_link_libraries(raytracer_distributed PRIVATE OpenSSL::Crypto)
add_executable(controller src/controller/main.cpp)
target_link_libraries(controller PRIVATE raytracer_distributed)
add_executable(worker src/worker/main.cpp)
target_link_libraries(worker PRIVATE raytracer_distributed)
if(BUILD_TESTING)
  add_executable(rfc_scheduler_test tests/distributed/test_scheduler.cpp)
  target_link_libraries(rfc_scheduler_test PRIVATE raytracer_distributed)
  add_test(NAME rfc_scheduler_test COMMAND rfc_scheduler_test)
endif()

add_executable(rfc_render src/tools/render_scene.cpp)
target_link_libraries(rfc_render PRIVATE raytracer_distributed)
add_executable(rfc_compare src/tools/compare_images.cpp)
target_link_libraries(rfc_compare PRIVATE lodepng)
if(BUILD_TESTING)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_test(NAME rfc_tcp_integration COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/distributed/integration.py $<TARGET_FILE:controller> $<TARGET_FILE:worker> $<TARGET_FILE:rfc_compare>)
  set_tests_properties(rfc_tcp_integration PROPERTIES TIMEOUT 65)
endif()

if(BUILD_TESTING)
  target_sources(raytracer_tests PRIVATE tests/distributed/test_rfc_rules.cpp)
  target_link_libraries(raytracer_tests PRIVATE raytracer_distributed)
endif()

target_link_libraries(raytracer PRIVATE raytracer_distributed)
