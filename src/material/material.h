#pragma once

#include <memory>
#include "colour/colour.h"
#include "math/vector.h"

class Material {
public:
    virtual ~Material() = default;

    virtual Colour shade(
        const Vector& normal,
        const Vector& toLight
    ) const = 0;
};

using MaterialPtr = std::shared_ptr<const Material>;
