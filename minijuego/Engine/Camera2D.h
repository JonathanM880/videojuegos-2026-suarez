#ifndef ENGINE_CAMERA2D_H
#define ENGINE_CAMERA2D_H

#include "Vector2D.h"
#include <SDL.h>

namespace Engine {

class Camera2D {
public:
    Camera2D(float viewWidth, float viewHeight, float worldWidth, float worldHeight);

    void followCavern(const Vector2D& targetCenter, float cavernLimitX);
    void lockToRing(float ringStartX, float ringStartY, float screenOffsetX);

    Vector2D worldToScreen(const Vector2D& worldPos) const;
    SDL_Rect worldToScreenRect(float x, float y, float w, float h) const;

    Vector2D getPosition() const { return m_position; }
    float getScreenOffsetX() const { return m_screenOffsetX; }
    bool isRingLocked() const { return m_ringLocked; }

private:
    Vector2D m_position{0.0f, 0.0f};
    float m_viewWidth = 1024.0f;
    float m_viewHeight = 576.0f;
    float m_worldWidth = 2048.0f;
    float m_worldHeight = 768.0f;
    float m_screenOffsetX = 0.0f;
    bool m_ringLocked = false;
};

} // namespace Engine

#endif // ENGINE_CAMERA2D_H