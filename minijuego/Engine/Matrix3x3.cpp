#include "Matrix3x3.h"
#include <cmath>

namespace Engine {

namespace {
constexpr float PI = 3.14159265358979323846f;
}

Matrix3x3::Matrix3x3() {
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            m[r][c] = (r == c) ? 1.0f : 0.0f;
        }
    }
}

Matrix3x3 Matrix3x3::identity() {
    return Matrix3x3();
}

Matrix3x3 Matrix3x3::translation(float tx, float ty) {
    Matrix3x3 mat = identity();
    mat.m[0][2] = tx;
    mat.m[1][2] = ty;
    return mat;
}

Matrix3x3 Matrix3x3::translation(const Vector2D& t) {
    return translation(t.x, t.y);
}

Matrix3x3 Matrix3x3::rotation(float radians) {
    Matrix3x3 mat = identity();
    float c = std::cos(radians);
    float s = std::sin(radians);
    mat.m[0][0] = c;
    mat.m[0][1] = -s;
    mat.m[1][0] = s;
    mat.m[1][1] = c;
    return mat;
}

Matrix3x3 Matrix3x3::rotationDegrees(float degrees) {
    return rotation(degrees * (PI / 180.0f));
}

Matrix3x3 Matrix3x3::scaling(float sx, float sy) {
    Matrix3x3 mat = identity();
    mat.m[0][0] = sx;
    mat.m[1][1] = sy;
    return mat;
}

Matrix3x3 Matrix3x3::scaling(float uniformScale) {
    return scaling(uniformScale, uniformScale);
}

Matrix3x3 Matrix3x3::operator*(const Matrix3x3& other) const {
    Matrix3x3 result;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            result.m[r][c] = m[r][0] * other.m[0][c] +
                           m[r][1] * other.m[1][c] +
                           m[r][2] * other.m[2][c];
        }
    }
    return result;
}

Vector2D Matrix3x3::transformPoint(const Vector2D& point) const {
    float x = m[0][0] * point.x + m[0][1] * point.y + m[0][2] * 1.0f;
    float y = m[1][0] * point.x + m[1][1] * point.y + m[1][2] * 1.0f;
    float w = m[2][0] * point.x + m[2][1] * point.y + m[2][2] * 1.0f;
    if (std::abs(w) > 1e-6f && std::abs(w - 1.0f) > 1e-6f) {
        return Vector2D(x / w, y / w);
    }
    return Vector2D(x, y);
}

Vector2D Matrix3x3::transformVector(const Vector2D& vec) const {
    float x = m[0][0] * vec.x + m[0][1] * vec.y;
    float y = m[1][0] * vec.x + m[1][1] * vec.y;
    return Vector2D(x, y);
}

Vector2D Matrix3x3::getTranslation() const {
    return Vector2D(m[0][2], m[1][2]);
}

Vector2D Matrix3x3::getScale() const {
    float sx = std::sqrt(m[0][0] * m[0][0] + m[1][0] * m[1][0]);
    float sy = std::sqrt(m[0][1] * m[0][1] + m[1][1] * m[1][1]);
    return Vector2D(sx, sy);
}

} // namespace Engine