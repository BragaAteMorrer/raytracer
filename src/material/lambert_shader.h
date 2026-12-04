#pragma once

#include "material/material.h"

class LambertShader final : public Material {
public:
    explicit LambertShader(const Colour& colour);

    Colour shade(
        const Hit& hit,
        const Light& light
    ) const override;

private:
    Colour _colour;
};
