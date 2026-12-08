#pragma once
#include <memory>
#include "colour/colour.h"
#include "math/vector.h"

struct Hit;
class Light;

class Material {
public:
    virtual ~Material() = default;
    virtual Colour shade(const Hit& hit, const Light& light) const = 0;
    virtual bool receivesLight() const { return false; }
    virtual Colour ambient(double) const { return Colour(0, 0, 0); }
    virtual double reflectivity() const { return 0.0; }
};

using MaterialPtr = std::shared_ptr<const Material>;
