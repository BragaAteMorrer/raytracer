#pragma once

#include <memory>
#include <string>

#include "distributed/messages.h"
#include "image/image.h"
#include "render/camera.h"
#include "render/ray_tracer.h"
#include "render/sampler.h"

// What a worker does with a job: render that tile of that scene.
class JobRenderer {
public:
    virtual ~JobRenderer() = default;
    // Throws std::invalid_argument for a scene it does not know or a bad tile.
    virtual Image render(const JobMessage& job) const = 0;
};

// Renders one named scene as seen from one camera. Holds a reference to the
// tracer, which must outlive it.
class SceneJobRenderer final : public JobRenderer {
public:
    // Throws std::invalid_argument if sampler is null or threads is less than 1.
    SceneJobRenderer(std::string scene, const RayTracer& tracer, const Camera& camera,
                     std::shared_ptr<const Sampler> sampler, int threads);

    Image render(const JobMessage& job) const override;

private:
    std::string _scene;
    const RayTracer& _tracer;
    Camera _camera;
    std::shared_ptr<const Sampler> _sampler;
    int _threads;
};
