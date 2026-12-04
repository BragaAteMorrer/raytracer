#pragma once

class Vector {
public:
    Vector(double x, double y, double z);
    double x() const;
    double y() const;
    double z() const;
    Vector operator+(const Vector& rhs) const;
    Vector operator-(const Vector& rhs) const;
    double dot(const Vector& rhs) const;
    Vector cross(const Vector& rhs) const;
    double length() const;
    Vector normalised() const;
private:
    double _x, _y, _z;
};
Vector operator*(double scalar, const Vector& v);
Vector operator*(const Vector& v, double scalar);
