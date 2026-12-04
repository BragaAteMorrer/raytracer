#include "material/lambert_shader.h"
#include "geometry/hit.h"
#include "light/light.h"

#include <algorithm>
#include <cmath>

LambertShader::LambertShader(const Colour& colour)
    : _colour(colour) {}

Colour LambertShader::shade(
    const Hit& hit,
    const Light& light
) const {
    const Vector offset = light.position() - hit.point;
    const double length = offset.length();

    if (!std::isfinite(length) || length == 0.0) {
        return Colour(0, 0, 0);
    }

    const Vector direction = (1.0 / length) * offset;
    const double intensity = std::clamp(
        hit.normal.dot(direction), 0.0, 1.0
    );

    const Colour lightColour = light.colour();

    return Colour(
        intensity * _colour.r() * lightColour.r(),
        intensity * _colour.g() * lightColour.g(),
        intensity * _colour.b() * lightColour.b()
    );
}
