#include "AABB.h"
#include <algorithm>
#include <cmath>

namespace Engine {

AABB::AABB(float xVal, float yVal, float wVal, float hVal)
    : x(xVal), y(yVal), w(wVal), h(hVal) {}

bool AABB::intersects(const AABB& other) const {
    return (x < other.x + other.w) &&
           (x + w > other.x) &&
           (y < other.y + other.h) &&
           (y + h > other.y);
}

Vector2D AABB::computeMTV(const AABB& solid) const {
    if (!intersects(solid)) {
        return Vector2D(0.0f, 0.0f);
    }

    float overlapLeft   = (x + w) - solid.x;
    float overlapRight  = (solid.x + solid.w) - x;
    float overlapTop    = (y + h) - solid.y;
    float overlapBottom = (solid.y + solid.h) - y;

    float minX = (overlapLeft < overlapRight) ? -overlapLeft : overlapRight;
    float minY = (overlapTop < overlapBottom) ? -overlapTop : overlapBottom;

    if (std::abs(minX) < std::abs(minY)) {
        return Vector2D(minX, 0.0f);
    }
    return Vector2D(0.0f, minY);
}

} // namespace Engine