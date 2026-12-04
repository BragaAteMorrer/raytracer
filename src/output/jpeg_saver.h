#pragma once
#include "output/image_saver.h"

class JpegSaver final : public ImageSaver {
public:
    explicit JpegSaver(int quality = 90);
    void save(const Image& image, const std::string& path) const override;
private:
    int _quality;
};
