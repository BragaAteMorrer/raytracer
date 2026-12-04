#pragma once

#include "material/material.h"

class LambertShader final : public Material {
public:
    explicit LambertShader(const Colour& colour);

    Colour shade(
        const Vector& normal,
        const Vector& toLight
    ) const override;

private:
    Colour _colour;
};
