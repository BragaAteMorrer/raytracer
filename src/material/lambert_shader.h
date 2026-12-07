#pragma once

#include "material/material.h"

class LambertShader final : public Material {
public:
    explicit LambertShader(const Colour& colour);

    Colour shade(
        const Hit& hit,
        const ShadingContext& context
    ) const override;

private:
    Colour _colour;
};
