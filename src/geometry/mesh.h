#pragma once
#include <array>
#include <istream>
#include <vector>
#include "geometry/triangle.h"

class Mesh final : public Shape {
public:
    Mesh(std::istream& obj, const Vector& position, const MaterialPtr& material);
    std::optional<Hit> hit(const Ray& ray) const override;
    std::size_t triangleCount() const { return _faces.size(); }
private:
    struct Bounds {
        std::array<double, 3> lo, hi;
    };
    struct Face {
        Triangle triangle;
        Bounds bounds;
        std::size_t order;
    };
    struct Node {
        Bounds bounds;
        std::size_t begin, end, left, right;
    };
    std::vector<Face> _faces;
    std::vector<Node> _nodes;
    std::size_t build(std::size_t begin, std::size_t end);
    static bool intersects(const Bounds& bounds, const Ray& ray, double limit);
    void visit(std::size_t node, const Ray& ray, std::optional<Hit>& best, std::size_t& order) const;
};
