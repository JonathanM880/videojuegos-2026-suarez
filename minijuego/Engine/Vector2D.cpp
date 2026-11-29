#include "Vector2D.h"
#include <cmath>

namespace Engine {

Vector2D::Vector2D(float xVal, float yVal) : x(xVal), y(yVal) {}

Vector2D Vector2D::operator+(const Vector2D& other) const {
    return Vector2D(x + other.x, y + other.y);
}

Vector2D Vector2D::operator-(const Vector2D& other) const {
    return Vector2D(x - other.x, y - other.y);
}

Vector2D Vector2D::operator*(float scalar) const {
    return Vector2D(x * scalar, y * scalar);
}

Vector2D Vector2D::operator/(float scalar) const {
    if (std::abs(scalar) < 1e-6f) {
        return Vector2D(0.0f, 0.0f);
    }
    return Vector2D(x / scalar, y / scalar);
}

Vector2D& Vector2D::operator+=(const Vector2D& other) {
    x += other.x;
    y += other.y;
    return *this;
}

Vector2D& Vector2D::operator-=(const Vector2D& other) {
    x -= other.x;
    y -= other.y;
    return *this;
}

Vector2D& Vector2D::operator*=(float scalar) {
    x *= scalar;
    y *= scalar;
    return *this;
}

float Vector2D::length() const {
    return std::sqrt(x * x + y * y);
}

float Vector2D::lengthSquared() const {
    return x * x + y * y;
}

Vector2D Vector2D::normalized() const {
    float mag = length();
    if (mag < 1e-6f) {
        return Vector2D(0.0f, 0.0f);
    }
    return Vector2D(x / mag, y / mag);
}

float Vector2D::dot(const Vector2D& other) const {
    return (x * other.x) + (y * other.y);
}

Vector2D Vector2D::lerp(const Vector2D& a, const Vector2D& b, float t) {
    return Vector2D(
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t
    );
}

} // namespace Engine