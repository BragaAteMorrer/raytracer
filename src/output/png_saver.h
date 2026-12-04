#pragma once

#include "output/image_saver.h"

class PngSaver final : public ImageSaver {
public:
    void save(const Image& image, const std::string& path) const override;
};
