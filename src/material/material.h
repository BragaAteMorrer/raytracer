#pragma once

#include <memory>
#include "colour/colour.h"
#include "math/vector.h"

struct Hit;
class Light;

class Material {
public:
    virtual ~Material() = default;

    virtual Colour shade(
        const Hit& hit,
        const Light& light
    ) const = 0;
};

using MaterialPtr = std::shared_ptr<const Material>;
