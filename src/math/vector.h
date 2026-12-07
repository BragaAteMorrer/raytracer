#pragma once

class Vector {
public:
    Vector(double x, double y, double z);
    double x() const;
    double y() const;
    double z() const;
    Vector operator+(const Vector& rhs) const;
    Vector operator-(const Vector& rhs) const;
    Vector operator-() const;
    double dot(const Vector& rhs) const;
    Vector cross(const Vector& rhs) const;
    double length() const;
    Vector normalised() const;
    // Mirror this direction about a surface; normal must be unit length.
    Vector reflect(const Vector& normal) const;
private:
    double _x, _y, _z;
};
Vector operator*(double scalar, const Vector& v);
Vector operator*(const Vector& v, double scalar);
Vector componentMin(const Vector& a, const Vector& b);
Vector componentMax(const Vector& a, const Vector& b);
