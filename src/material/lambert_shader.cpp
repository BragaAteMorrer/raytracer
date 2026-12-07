#include "material/lambert_shader.h"
#include "geometry/hit.h"
#include "geometry/surface_offset.h"
#include "render/shading_context.h"

#include <algorithm>
#include <cmath>

namespace {
// Diffuse light arriving at the hit from one point light, before surface colour.
Colour diffuse(const Hit& hit, const Light& light) {
    const Vector offset = light.position() - hit.point;
    const double length = offset.length();

    if (!std::isfinite(length) || length == 0.0) {
        return Colour(0, 0, 0);
    }

    const Vector direction = (1.0 / length) * offset;
    const double intensity = std::clamp(
        hit.normal.dot(direction), 0.0, 1.0
    );
    return intensity * light.colour();
}
}

LambertShader::LambertShader(const Colour& colour)
    : _colour(colour) {}

Colour LambertShader::shade(
    const Hit& hit,
    const ShadingContext& context
) const {
    // Ambient light reaches every point; direct light depends on the angle to each
    // light that is not blocked. No clamping here: savers clamp when the image is written.
    const Vector shadowOrigin = offsetFromSurface(hit);
    Colour received = context.ambient();
    for (const Light& light : context.lights()) {
        if (!context.occluded(shadowOrigin, light.position())) {
            received = received + diffuse(hit, light);
        }
    }
    return _colour * received;
}
