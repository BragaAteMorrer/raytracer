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

// Colour arithmetic does not clamp: light accumulates, and savers clamp on output.
Colour operator+(const Colour& lhs, const Colour& rhs);
Colour operator*(const Colour& lhs, const Colour& rhs);
Colour operator*(double factor, const Colour& colour);
Colour operator*(const Colour& colour, double factor);

bool approxEqual(const Colour& lhs, const Colour& rhs, double tolerance = 1e-9);
