#pragma once

#include <istream>

#include "mesh/mesh_loader.h"
#include "scene/scene.h"

// The demo: a floor at y = 0 lit from up and to the left, two large spheres
// floating behind, and a row of eight objects in front, left to right: blue
// mirror sphere, red cube, gold monkey, purple icosphere, pink mirror sphere,
// green monkey, blue cube, yellow icosphere. Seen best from (0, 1.2, -6)
// looking along +Z with a 50 degree vertical field of view.
//
// Both monkeys are read from monkeyObj with loader. Errors from the loader
// (such as std::runtime_error for a bad file) are passed on.
Scene buildDemoScene(const MeshLoader& loader, std::istream& monkeyObj);
