#include "Entity.h"

namespace Game {

Entity::Entity(const Engine::Vector2D& pos, const Engine::Vector2D& baseSize)
    : m_position(pos),
      m_prevPosition(pos),
      m_baseSize(baseSize) {
    updateWorldMatrix();
}

void Entity::savePreviousState() {
    m_prevPosition = m_position;
}

Engine::Vector2D Entity::getInterpolatedPosition(float alpha) const {
    return Engine::Vector2D::lerp(m_prevPosition, m_position, alpha);
}

Engine::AABB Entity::getAABB() const {
    float w = m_baseSize.x * m_scale;
    float h = m_baseSize.y * m_scale;
    return Engine::AABB(m_position.x, m_position.y, w, h);
}

Engine::AABB Entity::getInterpolatedAABB(float alpha) const {
    Engine::Vector2D interp = getInterpolatedPosition(alpha);
    float w = m_baseSize.x * m_scale;
    float h = m_baseSize.y * m_scale;
    return Engine::AABB(interp.x, interp.y, w, h);
}

void Entity::setPosition(const Engine::Vector2D& pos) {
    m_position = pos;
    updateWorldMatrix();
}

void Entity::setScale(float scale) {
    m_scale = scale;
    updateWorldMatrix();
}

void Entity::updateWorldMatrix() {
    Engine::Matrix3x3 t = Engine::Matrix3x3::translation(m_position);
    Engine::Matrix3x3 r = Engine::Matrix3x3::rotationDegrees(m_rotationDeg);
    Engine::Matrix3x3 s = Engine::Matrix3x3::scaling(m_scale);
    m_worldMatrix = t * r * s;
}

} // namespace Game