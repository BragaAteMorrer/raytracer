#pragma once

#include "material/material.h"

struct Hit {
    double t;
    Vector point;
    Vector normal;
    MaterialPtr material;
};
