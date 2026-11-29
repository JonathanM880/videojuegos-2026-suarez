#ifndef GAME_VILLANO_H
#define GAME_VILLANO_H

#include "Entity.h"
#include "../Engine/Camera2D.h"

namespace Game {

class Villano : public Entity {
public:
    Villano(const Engine::Vector2D& pos, const Engine::Vector2D& size, int hp);
    ~Villano() override = default;

    virtual void renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha) = 0;

    virtual void takeDamage(int amount = 1);
    int getHP() const { return m_hp; }
    bool isDefeated() const { return m_defeated; }

protected:
    int m_hp = 1;
    bool m_defeated = false;
    float m_animTimer = 0.0f;
    int m_animFrame = 0;
    bool m_facingLeft = false;
};

} // namespace Game

#endif // GAME_VILLANO_H