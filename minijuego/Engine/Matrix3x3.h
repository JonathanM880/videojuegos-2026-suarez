#ifndef ENGINE_MATRIX3X3_H
#define ENGINE_MATRIX3X3_H

#include "Vector2D.h"

namespace Engine {

class Matrix3x3 {
public:
    float m[3][3];

    Matrix3x3();

    static Matrix3x3 identity();
    static Matrix3x3 translation(float tx, float ty);
    static Matrix3x3 translation(const Vector2D& t);
    static Matrix3x3 rotation(float radians);
    static Matrix3x3 rotationDegrees(float degrees);
    static Matrix3x3 scaling(float sx, float sy);
    static Matrix3x3 scaling(float uniformScale);

    Matrix3x3 operator*(const Matrix3x3& other) const;

    Vector2D transformPoint(const Vector2D& point) const;
    Vector2D transformVector(const Vector2D& vec) const;

    Vector2D getTranslation() const;
    Vector2D getScale() const;
};

} // namespace Engine

#endif // ENGINE_MATRIX3X3_H