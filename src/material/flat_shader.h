#pragma once

#include "material/material.h"

class FlatShader final : public Material {
public:
    explicit FlatShader(const Colour& colour);

    Colour shade(
        const Vector& normal,
        const Vector& toLight
    ) const override;

private:
    Colour _colour;
};
