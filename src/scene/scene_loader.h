#pragma once
#include <filesystem>
#include <istream>
#include "render/camera.h"

struct LoadedScene {
    Camera camera;
    Scene scene;
    int width;
    int height;
};

LoadedScene loadScene(std::istream& input, const std::filesystem::path& assetRoot);
LoadedScene loadScene(const std::filesystem::path& path);
