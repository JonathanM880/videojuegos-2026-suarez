#ifndef GAME_ENTITY_H
#define GAME_ENTITY_H

#include "../Engine/AABB.h"
#include "../Engine/Matrix3x3.h"
#include "../Engine/Vector2D.h"
#include <SDL.h>

namespace Game {

class Entity {
public:
    Entity(const Engine::Vector2D& pos, const Engine::Vector2D& baseSize);
    virtual ~Entity() = default;

    void savePreviousState();
    Engine::Vector2D getInterpolatedPosition(float alpha) const;

    virtual void update(float dt) = 0;
    virtual void render(SDL_Renderer* renderer, const SDL_Rect& screenRect) = 0;

    Engine::AABB getAABB() const;
    Engine::AABB getInterpolatedAABB(float alpha) const;

    Engine::Vector2D getPosition() const { return m_position; }
    void setPosition(const Engine::Vector2D& pos);

    Engine::Vector2D getVelocity() const { return m_velocity; }
    void setVelocity(const Engine::Vector2D& vel) { m_velocity = vel; }

    Engine::Vector2D getBaseSize() const { return m_baseSize; }
    void setBaseSize(const Engine::Vector2D& size) { m_baseSize = size; updateWorldMatrix(); }
    float getScale() const { return m_scale; }
    void setScale(float scale);

    const Engine::Matrix3x3& getWorldMatrix() const { return m_worldMatrix; }

    bool isActive() const { return m_active; }
    void setActive(bool active) { m_active = active; }

protected:
    void updateWorldMatrix();

    Engine::Vector2D m_position{0.0f, 0.0f};
    Engine::Vector2D m_prevPosition{0.0f, 0.0f};
    Engine::Vector2D m_velocity{0.0f, 0.0f};
    Engine::Vector2D m_baseSize{64.0f, 64.0f};
    float m_scale = 1.0f;
    float m_rotationDeg = 0.0f;
    Engine::Matrix3x3 m_worldMatrix;
    bool m_active = true;
};

} // namespace Game

#endif // GAME_ENTITY_H