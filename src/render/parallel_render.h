#pragma once

#include "render/render_strategy.h"

// Splits the image into one block of consecutive rows per thread. Threads
// only read the camera, tracer and scene, and each writes its own rows, so
// nothing is locked. The tracer must be safe to call from several threads
// at once (Tracer is: it only reads).
class ParallelRender final : public RenderStrategy {
public:
    // Uses one thread per hardware thread (at least one).
    ParallelRender();
    // Throws std::invalid_argument if threads is less than 1.
    explicit ParallelRender(int threads);

    int threads() const { return _threads; }

    // Never starts more threads than the image has rows. An exception
    // thrown on a worker thread is rethrown here once all threads finish.
    Image render(const Camera& camera, const RayTracer& tracer, int width,
                 int height) const override;

private:
    int _threads;
};
