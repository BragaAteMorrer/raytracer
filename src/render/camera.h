#pragma once

#include "image/image.h"
#include "render/ray_tracer.h"

class Camera {
public:
    Camera(const Vector& eye, const Vector& screenCentre, double screenWidth);
    Ray rayThroughPixel(int column, int row, int width, int height) const;
    Image render(const RayTracer& tracer, int width, int height) const;

private:
    Vector _eye;
    Vector _screenCentre;
    double _screenWidth;
};
