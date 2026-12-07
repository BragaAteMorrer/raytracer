#include "render/trace.h"

#include "render/tracer.h"

Colour trace(const Ray& ray, const Scene& scene) {
    return Tracer(scene).trace(ray, 0);
}
