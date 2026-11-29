#ifndef GAME_PROYECTIL_H
#define GAME_PROYECTIL_H

#include "Entity.h"
#include "../Engine/Camera2D.h"

namespace Game {

class Proyectil : public Entity {
public:
    Proyectil(const Engine::Vector2D& pos, const Engine::Vector2D& velocity, float lifeTime = 4.0f);

    void update(float dt) override;
    void render(SDL_Renderer* renderer, const SDL_Rect& screenRect) override;

    void setTexture(SDL_Texture* sheetTex);
    void renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha);

private:
    float m_lifeTimer = 4.0f;
    double m_angleDeg = 0.0;
    SDL_Texture* m_texture = nullptr;
    int m_cellW = 128;
    int m_cellH = 128;
};

} // namespace Game

#endif // GAME_PROYECTIL_H