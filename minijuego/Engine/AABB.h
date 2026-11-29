#ifndef ENGINE_AABB_H
#define ENGINE_AABB_H

#include "Vector2D.h"

namespace Engine {

struct AABB {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    AABB() = default;
    AABB(float xVal, float yVal, float wVal, float hVal);

    float left() const { return x; }
    float right() const { return x + w; }
    float top() const { return y; }
    float bottom() const { return y + h; }
    Vector2D center() const { return Vector2D(x + w * 0.5f, y + h * 0.5f); }

    bool intersects(const AABB& other) const;

    // Calcula el Vector de Traslacion Minimo (MTV) para sacar 'this' fuera de 'solid'
    Vector2D computeMTV(const AABB& solid) const;
};

} // namespace Engine

#endif // ENGINE_AABB_H