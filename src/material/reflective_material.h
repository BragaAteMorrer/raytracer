#pragma once

#include "material/material.h"

// Decorator: adds a mirror reflection on top of any other material.
// shade = (1 - reflectivity) * base + reflectivity * tint * (colour seen along the reflected ray)
class ReflectiveMaterial final : public Material {
public:
    // reflectivity in [0, 1]; tint channels finite and not negative.
    ReflectiveMaterial(MaterialPtr base, double reflectivity, const Colour& tint = Colour(1, 1, 1));

    Colour shade(
        const Hit& hit,
        const ShadingContext& context
    ) const override;

private:
    MaterialPtr _base;
    double _reflectivity;
    Colour _tint;
};
