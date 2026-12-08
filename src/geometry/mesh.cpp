#include "geometry/mesh.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
std::array<double, 3> coordinates(const Vector& v) { return {v.x(), v.y(), v.z()}; }
std::size_t vertexIndex(const std::string& token, std::size_t count) {
    const auto slash = token.find('/');
    const std::string index = token.substr(0, slash);
    long long value = 0;
    const auto parsed = std::from_chars(index.data(), index.data() + index.size(), value);
    if (parsed.ec != std::errc{} || parsed.ptr != index.data() + index.size() || value == 0)
        throw std::invalid_argument("Invalid OBJ vertex index");
    const auto size = static_cast<long long>(count);
    if (value < 0) value = size + value + 1;
    if (value <= 0 || value > size) throw std::invalid_argument("OBJ vertex index out of bounds");
    return static_cast<std::size_t>(value - 1);
}
}

Mesh::Mesh(std::istream& obj, const Vector& position, const MaterialPtr& material) {
    if (!material) throw std::invalid_argument("Mesh requires a material");
    std::vector<Vector> vertices;
    std::string line;
    while (std::getline(obj, line)) {
        std::istringstream input(line);
        std::string kind;
        input >> kind;
        if (kind == "v") {
            double x, y, z;
            if (!(input >> x >> y >> z) || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
                throw std::invalid_argument("Invalid OBJ vertex");
            vertices.push_back(position + Vector(x, y, z));
        } else if (kind == "f") {
            std::vector<std::size_t> face;
            std::string token;
            while (input >> token && token[0] != '#') face.push_back(vertexIndex(token, vertices.size()));
            if (face.size() < 3) throw std::invalid_argument("OBJ face requires three vertices");
            for (std::size_t i = 1; i + 1 < face.size(); ++i) {
                const Vector a = vertices[face[0]], b = vertices[face[i]], c = vertices[face[i+1]];
                if ((b-a).cross(c-a).length() == 0) continue;
                const auto av = coordinates(a), bv = coordinates(b), cv = coordinates(c);
                Bounds box{};
                for (std::size_t axis = 0; axis < 3; ++axis) {
                    box.lo[axis] = std::min({av[axis], bv[axis], cv[axis]});
                    box.hi[axis] = std::max({av[axis], bv[axis], cv[axis]});
                }
                _faces.push_back(Face{Triangle(a, b, c, material), box, _faces.size()});
            }
        }
        // Texture, authored normal, grouping and MTL records are not needed for this flat-shaded importer.
    }
    if (obj.bad() || _faces.empty()) throw std::invalid_argument("OBJ has no readable triangles");
    build(0, _faces.size());
}

std::size_t Mesh::build(std::size_t begin, std::size_t end) {
    Bounds box = _faces[begin].bounds;
    for (std::size_t i = begin + 1; i < end; ++i)
        for (std::size_t axis = 0; axis < 3; ++axis) {
            box.lo[axis] = std::min(box.lo[axis], _faces[i].bounds.lo[axis]);
            box.hi[axis] = std::max(box.hi[axis], _faces[i].bounds.hi[axis]);
        }
    const auto node = _nodes.size();
    _nodes.push_back(Node{box, begin, end, 0, 0});
    if (end - begin <= 4) return node;
    std::size_t axis = 0;
    for (std::size_t i = 1; i < 3; ++i)
        if (box.hi[i] - box.lo[i] > box.hi[axis] - box.lo[axis]) axis = i;
    const auto middle = begin + (end - begin) / 2;
    std::nth_element(_faces.begin() + begin, _faces.begin() + middle, _faces.begin() + end,
        [axis](const Face& a, const Face& b) {
            const double ac = a.bounds.lo[axis] / 2 + a.bounds.hi[axis] / 2;
            const double bc = b.bounds.lo[axis] / 2 + b.bounds.hi[axis] / 2;
            return ac == bc ? a.order < b.order : ac < bc;
        });
    const auto left = build(begin, middle);
    const auto right = build(middle, end);
    _nodes[node].left = left;
    _nodes[node].right = right;
    return node;
}

bool Mesh::intersects(const Bounds& box, const Ray& ray, double limit) {
    const auto origin = coordinates(ray.origin()), direction = coordinates(ray.direction());
    double near = 0, far = limit;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (direction[axis] == 0) {
            if (origin[axis] < box.lo[axis] || origin[axis] > box.hi[axis]) return false;
            continue;
        }
        double a = (box.lo[axis] - origin[axis]) / direction[axis];
        double b = (box.hi[axis] - origin[axis]) / direction[axis];
        if (a > b) std::swap(a, b);
        near = std::max(near, a);
        far = std::min(far, b);
        if (near > far) return false;
    }
    return far > 0;
}

void Mesh::visit(std::size_t node, const Ray& ray, std::optional<Hit>& best, std::size_t& order) const {
    const auto& n = _nodes[node];
    if (!intersects(n.bounds, ray, best ? best->t : std::numeric_limits<double>::infinity())) return;
    if (n.left != 0) {
        visit(n.left, ray, best, order);
        visit(n.right, ray, best, order);
        return;
    }
    for (std::size_t i = n.begin; i < n.end; ++i) {
        const auto candidate = _faces[i].triangle.hit(ray);
        if (candidate && (!best || candidate->t < best->t ||
                (candidate->t == best->t && _faces[i].order < order))) {
            best = candidate;
            order = _faces[i].order;
        }
    }
}

std::optional<Hit> Mesh::hit(const Ray& ray) const {
    std::optional<Hit> best;
    std::size_t order = 0;
    visit(0, ray, best, order);
    return best;
}
