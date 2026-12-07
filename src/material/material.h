#pragma once

#include <memory>
#include "colour/colour.h"
#include "math/vector.h"

struct Hit;
class ShadingContext;

class Material {
public:
    virtual ~Material() = default;

    virtual Colour shade(
        const Hit& hit,
        const ShadingContext& context
    ) const = 0;
};

using MaterialPtr = std::shared_ptr<const Material>;
