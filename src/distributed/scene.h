#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "render/camera.h"
#include "scene/scene.h"

namespace distributed {
using Json = nlohmann::json;
using Assets = std::map<std::string,std::string>;
using Bytes = std::vector<unsigned char>;
struct Bundle { Json scene; Assets assets; std::string raw; };
struct LoadedScene {
    Scene scene;
    Camera camera;
    Colour background;
    int width, height, reflections;
};
struct Tile { int x,y,width,height; };
Json parseJson(const std::string& text);
Bundle readBundle(const std::filesystem::path& path);
LoadedScene loadScene(const Json& json, const Assets& assets);
unsigned char rgbByte(double value);
Bytes renderTile(const LoadedScene& scene, const Tile& tile);
void writeRgbPng(const std::filesystem::path& path, const Bytes& bytes, int width, int height);
}
