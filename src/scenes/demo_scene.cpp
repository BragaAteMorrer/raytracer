#include "scenes/demo_scene.h"

#include <iterator>
#include <memory>
#include <sstream>
#include <string>

#include "geometry/mesh.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/lambert_shader.h"
#include "material/reflective_material.h"
#include "mesh/primitives.h"

namespace {
MaterialPtr matte(double r, double g, double b) {
    return std::make_shared<LambertShader>(Colour(r, g, b));
}

// A coloured mirror: mostly reflection, tinted by its own colour.
MaterialPtr mirror(double r, double g, double b) {
    return std::make_shared<ReflectiveMaterial>(matte(r, g, b), 0.7, Colour(r, g, b));
}

// The front row: eight objects about one unit wide, standing on the floor.
constexpr double rowZ = 0.5;
constexpr double rowSpacing = 1.15;
constexpr double radius = 0.5;

double slotX(int slot) { return (slot - 3.5) * rowSpacing; }

// Sizes a unit-sized model, turns it about Y and stands it in a slot.
Transform inSlot(int slot, double scale, double turnDegrees, double height) {
    return Transform::scaling(Vector(scale, scale, scale))
        .then(Transform::rotationY(turnDegrees))
        .then(Transform::translation(Vector(slotX(slot), height, rowZ)));
}

void addSphere(Scene& scene, int slot, const MaterialPtr& material) {
    scene.add(std::make_unique<Sphere>(Vector(slotX(slot), radius, rowZ), radius, material));
}

void addCube(Scene& scene, int slot, const MaterialPtr& material) {
    // The unit cube is 2 wide: half-size 0.36 keeps it inside its slot
    // even turned 30 degrees (0.72 * (cos 30 + sin 30) = 0.98), on the floor.
    const double half = 0.36;
    scene.add(std::make_unique<Mesh>(placeMesh(makeCube(material), inSlot(slot, half, 30, half))));
}

void addIcosphere(Scene& scene, int slot, const MaterialPtr& material) {
    // Level 1 for the low-poly look. It has a vertex at (0, -1, 0), and a turn
    // about Y keeps it there, so it rests on the floor.
    scene.add(std::make_unique<Mesh>(
        placeMesh(makeIcosphere(1, material), inSlot(slot, radius, 20, radius))));
}

void addMonkey(Scene& scene, int slot, const MaterialPtr& material, const MeshLoader& loader,
               const std::string& obj) {
    // Blender's Suzanne is about 2.7 wide and 2 tall around the origin, and
    // its face looks along +Z in an OBJ exported with Blender's defaults;
    // turn it 180 degrees to face the camera. At scale 0.34 it is about 0.93
    // wide, and its chin (about 1 below its centre) rests on the floor.
    std::istringstream input(obj);
    scene.add(std::make_unique<Mesh>(loader.load(input, material, inSlot(slot, 0.34, 180, 0.34))));
}
}

Scene buildDemoScene(const MeshLoader& loader, std::istream& monkeyObj) {
    // Read once: both monkeys are built from the same text.
    const std::string monkey{std::istreambuf_iterator<char>(monkeyObj),
                             std::istreambuf_iterator<char>()};

    Scene scene(Light(Vector(-8, 10, -6), Colour(1, 1, 1)));
    scene.setAmbient(Colour(0.08, 0.08, 0.08));

    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(0, 1, 0),
        std::make_shared<ReflectiveMaterial>(matte(0.6, 0.6, 0.6), 0.25)));

    // Two large spheres floating behind the row.
    scene.add(std::make_unique<Sphere>(Vector(-3.5, 3.2, 9), 2.5, matte(0.45, 0.28, 0.15)));
    scene.add(std::make_unique<Sphere>(Vector(3.8, 2.8, 11), 2.5, matte(0.5, 0.5, 0.52)));

    // The front row, left to right.
    addSphere(scene, 0, mirror(0.35, 0.55, 1.0));
    addCube(scene, 1, matte(0.85, 0.1, 0.1));
    addMonkey(scene, 2, matte(0.95, 0.7, 0.2), loader, monkey);
    addIcosphere(scene, 3, matte(0.55, 0.25, 0.8));
    addSphere(scene, 4, mirror(1.0, 0.55, 0.75));
    addMonkey(scene, 5, matte(0.2, 0.75, 0.25), loader, monkey);
    addCube(scene, 6, matte(0.15, 0.3, 0.9));
    addIcosphere(scene, 7, matte(0.95, 0.85, 0.15));
    return scene;
}
