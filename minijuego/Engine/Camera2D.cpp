#include "Camera2D.h"
#include <algorithm>
#include <cmath>

namespace Engine {

Camera2D::Camera2D(float viewWidth, float viewHeight, float worldWidth, float worldHeight)
    : m_viewWidth(viewWidth),
      m_viewHeight(viewHeight),
      m_worldWidth(worldWidth),
      m_worldHeight(worldHeight) {}

void Camera2D::followCavern(const Vector2D& targetCenter, float cavernLimitX) {
    m_ringLocked = false;
    m_screenOffsetX = 0.0f;

    float desiredX = targetCenter.x - (m_viewWidth * 0.5f);
    float desiredY = targetCenter.y - (m_viewHeight * 0.5f);

    float maxCamX = std::max(0.0f, cavernLimitX - m_viewWidth);
    float maxCamY = std::max(0.0f, m_worldHeight - m_viewHeight);

    m_position.x = std::clamp(desiredX, 0.0f, maxCamX);
    m_position.y = std::clamp(desiredY, 0.0f, maxCamY);
}

void Camera2D::lockToRing(float ringStartX, float ringStartY, float screenOffsetX) {
    m_ringLocked = true;
    m_position.x = ringStartX;
    m_position.y = ringStartY;
    m_screenOffsetX = screenOffsetX;
}

Vector2D Camera2D::worldToScreen(const Vector2D& worldPos) const {
    return Vector2D(
        (worldPos.x - m_position.x) + m_screenOffsetX,
        worldPos.y - m_position.y
    );
}

SDL_Rect Camera2D::worldToScreenRect(float x, float y, float w, float h) const {
    SDL_Rect r;
    r.x = static_cast<int>(std::round((x - m_position.x) + m_screenOffsetX));
    r.y = static_cast<int>(std::round(y - m_position.y));
    r.w = static_cast<int>(std::round(w));
    r.h = static_cast<int>(std::round(h));
    return r;
}

} // namespace Engine