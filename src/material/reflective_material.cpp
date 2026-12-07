#include "material/reflective_material.h"

#include <cmath>
#include <stdexcept>
#include <utility>

#include "geometry/hit.h"
#include "geometry/surface_offset.h"
#include "render/shading_context.h"

ReflectiveMaterial::ReflectiveMaterial(MaterialPtr base, double reflectivity, const Colour& tint)
    : _base(std::move(base)), _reflectivity(reflectivity), _tint(tint) {
    if (!_base) {
        throw std::invalid_argument("Reflective material requires a base material");
    }
    if (!(reflectivity >= 0.0 && reflectivity <= 1.0)) {
        throw std::invalid_argument("Reflectivity must be between 0 and 1");
    }
    for (const double channel : {tint.r(), tint.g(), tint.b()}) {
        if (!std::isfinite(channel) || channel < 0.0) {
            throw std::invalid_argument("Reflection tint must be finite and not negative");
        }
    }
}

Colour ReflectiveMaterial::shade(
    const Hit& hit,
    const ShadingContext& context
) const {
    const Colour base = _base->shade(hit, context);
    if (_reflectivity == 0.0 || !context.canTraceDeeper()) {
        return base;
    }
    const Ray reflected(offsetFromSurface(hit), hit.incoming.reflect(hit.normal));
    const Colour seen = context.trace(reflected, context.depth() + 1);
    return (1.0 - _reflectivity) * base + _reflectivity * (_tint * seen);
}
