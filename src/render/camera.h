#pragma once

#include "geometry/ray.h"

// A pinhole camera at eye, looking at lookAt. up gives the roll: the image's
// up is the part of it perpendicular to the view, so it need not be exact.
// verticalFovDegrees is the angle between the top and bottom image edges;
// pixels are square, so the horizontal angle follows from the image's shape.
class Camera {
public:
    // Throws std::invalid_argument if eye equals lookAt, up is zero or along
    // the view direction, or the field of view is not in (0, 180) degrees.
    Camera(const Vector& eye, const Vector& lookAt, const Vector& up, double verticalFovDegrees);

    // The ray from the eye through the centre of a pixel; row 0 is the top.
    // Its direction is not normalised: it reaches the image plane one unit
    // in front of the eye.
    Ray rayThroughPixel(int column, int row, int width, int height) const;
    // The ray through any point of the image: x in [0, width] from the left
    // edge, y in [0, height] from the top, in pixels. Pixel (c, r) has its
    // centre at (c + 0.5, r + 0.5).
    Ray rayThrough(double x, double y, int width, int height) const;

private:
    Vector _eye;
    Vector _forward; // unit, towards lookAt
    Vector _right;   // unit
    Vector _up;      // unit, perpendicular to _forward and _right
    double _halfHeight; // tan(fov / 2): half the image plane's height
};
