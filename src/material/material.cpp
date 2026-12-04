#include "material/material.h"

#include <algorithm>

Colour Material::shade(const Vector& normal, const Vector& toLight) const {
    return std::max(0.0, normal.dot(toLight)) * _colour;
}
