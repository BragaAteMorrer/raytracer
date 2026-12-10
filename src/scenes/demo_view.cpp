#include "scenes/demo_view.h"

#include "render/grid_sampler.h"

Camera demoCamera() {
    return Camera(Vector(0, 1.2, -6), Vector(0, 1.2, 0), Vector(0, 1, 0), 50);
}

SolidBackground demoSky() { return SolidBackground(Colour(0.44, 0.62, 0.85)); }

std::shared_ptr<const Sampler> demoSampler() { return std::make_shared<GridSampler>(2); }
