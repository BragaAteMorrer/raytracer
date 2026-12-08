#pragma once
#include "image/image.h"
#include "scene/scene.h"

struct Tile {
    int x;
    int y;
    int width;
    int height;
};

class Camera {
public:
    Camera(const Vector& eye, const Vector& screenCentre, double screenWidth);
    Ray rayThroughPixel(int column, int row, int width, int height) const;
    Image render(const Scene& scene, int width, int height) const;
    Image renderTile(const Scene& scene, int imageWidth, int imageHeight, const Tile& tile) const;
private:
    Vector _eye;
    Vector _screenCentre;
    double _screenWidth;
};
