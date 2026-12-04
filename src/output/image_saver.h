#pragma once

#include <string>

#include "image/image.h"

class ImageSaver {
public:
    virtual ~ImageSaver() = default;

    // Write the complete image to path or report an output error with std::runtime_error.
    virtual void save(const Image& image, const std::string& path) const = 0;
};
