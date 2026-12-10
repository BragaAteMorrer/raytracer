#include "distributed/job_renderer.h"

#include <stdexcept>
#include <utility>

#include "render/tile_render.h"

SceneJobRenderer::SceneJobRenderer(std::string scene, const RayTracer& tracer,
                                   const Camera& camera, std::shared_ptr<const Sampler> sampler,
                                   int threads)
    : _scene(std::move(scene)), _tracer(tracer), _camera(camera), _sampler(std::move(sampler)),
      _threads(threads) {
    if (!_sampler) {
        throw std::invalid_argument("A render needs a sampler");
    }
    if (threads < 1) {
        throw std::invalid_argument("A render needs at least one thread");
    }
}

Image SceneJobRenderer::render(const JobMessage& job) const {
    if (job.scene != _scene) {
        throw std::invalid_argument("Unknown scene '" + job.scene + "'");
    }
    return renderTile(_camera, _tracer, *_sampler, job.imageWidth, job.imageHeight,
                      Tile{job.x, job.y, job.width, job.height}, _threads);
}
