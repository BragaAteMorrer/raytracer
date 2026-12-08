#pragma once
#include "material/material.h"

class LambertShader final : public Material {
public:
    explicit LambertShader(const Colour& colour, double reflectivity = 0.0);
    Colour shade(const Hit& hit, const Light& light) const override;
    bool receivesLight() const override { return true; }
    Colour ambient(double intensity) const override;
    double reflectivity() const override { return _reflectivity; }
private:
    Colour _colour;
    double _reflectivity;
};
