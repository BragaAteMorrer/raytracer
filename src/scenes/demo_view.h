#pragma once

#include <memory>

#include "background/solid_background.h"
#include "render/camera.h"
#include "render/sampler.h"

// How the demo scene is looked at, shared by the local render (main.cpp) and
// the farm's worker so both give the same picture.

inline constexpr int demoWidth = 1920;
inline constexpr int demoHeight = 1080;

// Eye 1.2 up, looking level (horizon mid-image), 50 degree vertical view.
Camera demoCamera();
SolidBackground demoSky();
// 2 x 2 rays per pixel.
std::shared_ptr<const Sampler> demoSampler();
