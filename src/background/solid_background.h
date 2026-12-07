#pragma once

#include "background/background.h"

class SolidBackground final : public Background {
public:
    // Channels must be finite and not negative.
    explicit SolidBackground(const Colour& colour);
    Colour colour(const Ray& ray) const override;

private:
    Colour _colour;
};
