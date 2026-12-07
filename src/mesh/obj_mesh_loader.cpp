#include "mesh/obj_mesh_loader.h"

#include <charconv>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
[[noreturn]] void fail(int lineNumber, const std::string& message) {
    throw std::runtime_error("OBJ line " + std::to_string(lineNumber) + ": " + message);
}

// Reads the vertex index of one face corner ("i", "i/t", "i//n", "i/t/n")
// and turns it into a 0-based position in the vertices read so far.
std::size_t vertexIndex(const std::string& corner, std::size_t vertexCount, int lineNumber) {
    const std::string number = corner.substr(0, corner.find('/'));
    long index = 0;
    const char* end = number.data() + number.size();
    const auto [stop, error] = std::from_chars(number.data(), end, index);
    if (number.empty() || error != std::errc() || stop != end) {
        fail(lineNumber, "bad vertex index '" + corner + "'");
    }
    const long count = static_cast<long>(vertexCount);
    // 1 is the first vertex; -1 is the last one read so far.
    const long position = index > 0 ? index - 1 : count + index;
    if (index == 0 || position < 0 || position >= count) {
        fail(lineNumber, "vertex index " + std::to_string(index) + " is out of range (" +
                             std::to_string(vertexCount) + " vertices read)");
    }
    return static_cast<std::size_t>(position);
}
}

Mesh ObjMeshLoader::load(std::istream& input, const MaterialPtr& material,
                         const Transform& placement) const {
    std::vector<Vector> vertices;
    std::vector<Triangle> triangles;
    std::string text;
    int lineNumber = 0;

    while (std::getline(input, text)) {
        ++lineNumber;
        std::istringstream line(text.substr(0, text.find('#')));
        std::string keyword;
        line >> keyword;

        if (keyword == "v") {
            double x = 0, y = 0, z = 0;
            if (!(line >> x >> y >> z)) {
                fail(lineNumber, "a vertex needs three numbers");
            }
            // Placed once here, so the mesh is built directly in world space.
            vertices.push_back(placement.apply(Vector(x, y, z)));
        } else if (keyword == "f") {
            std::vector<std::size_t> corners;
            for (std::string corner; line >> corner;) {
                corners.push_back(vertexIndex(corner, vertices.size(), lineNumber));
            }
            if (corners.size() < 3) {
                fail(lineNumber, "a face needs at least three vertices");
            }
            // Fan from the first corner: a quad gives two triangles.
            for (std::size_t i = 1; i + 1 < corners.size(); ++i) {
                try {
                    triangles.emplace_back(vertices[corners[0]], vertices[corners[i]],
                                           vertices[corners[i + 1]], material);
                } catch (const std::invalid_argument& error) {
                    fail(lineNumber, std::string("bad face: ") + error.what());
                }
            }
        }
        // Anything else (vn, vt, o, g, s, usemtl, mtllib...) does not change the shape.
    }

    if (triangles.empty()) {
        throw std::runtime_error("OBJ has no faces");
    }
    return Mesh(std::move(triangles));
}
