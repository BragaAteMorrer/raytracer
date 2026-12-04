#pragma once

#include "material/material.h"

class FlatShader final : public Material {
public:
    explicit FlatShader(const Colour& colour);

    Colour shade(
        const Hit& hit,
        const Light& light
    ) const override;

private:
    Colour _colour;
};
