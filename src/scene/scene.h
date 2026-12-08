#pragma once
#include <memory>
#include <vector>
#include "geometry/shape.h"
#include "light/light.h"

struct RenderSettings {
    Colour background{0, 0, 0};
    double ambient = 0.0;
    unsigned reflections = 0;
    bool shadows = false;
};

class Scene {
public:
    explicit Scene(const Light& light, const RenderSettings& settings = {});
    const Light& light() const { return _light; }
    const RenderSettings& settings() const { return _settings; }
    void add(std::unique_ptr<Shape> shape);
    std::optional<Hit> nearestHit(const Ray& ray) const;
private:
    Light _light;
    RenderSettings _settings;
    std::vector<std::unique_ptr<Shape>> _shapes;
};
