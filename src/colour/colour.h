#pragma once

class Colour {
public:
    Colour(double r, double g, double b) : _r(r), _g(g), _b(b) {}
    double r() const { return _r; }
    double g() const { return _g; }
    double b() const { return _b; }

private:
    double _r;
    double _g;
    double _b;
};

inline Colour operator*(double factor, const Colour& colour) {
    return Colour(factor * colour.r(), factor * colour.g(), factor * colour.b());
}
