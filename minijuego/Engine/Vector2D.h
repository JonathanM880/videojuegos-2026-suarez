#ifndef ENGINE_VECTOR2D_H
#define ENGINE_VECTOR2D_H

namespace Engine {

struct Vector2D {
    float x = 0.0f;
    float y = 0.0f;

    Vector2D() = default;
    Vector2D(float xVal, float yVal);

    Vector2D operator+(const Vector2D& other) const;
    Vector2D operator-(const Vector2D& other) const;
    Vector2D operator*(float scalar) const;
    Vector2D operator/(float scalar) const;

    Vector2D& operator+=(const Vector2D& other);
    Vector2D& operator-=(const Vector2D& other);
    Vector2D& operator*=(float scalar);

    float length() const;
    float lengthSquared() const;
    Vector2D normalized() const;
    float dot(const Vector2D& other) const;

    static Vector2D lerp(const Vector2D& a, const Vector2D& b, float t);
};

} // namespace Engine

#endif // ENGINE_VECTOR2D_H