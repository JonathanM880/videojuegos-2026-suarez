#ifndef GAME_GARGOLA_H
#define GAME_GARGOLA_H

#include "Proyectil.h"
#include "Villano.h"
#include <memory>
#include <vector>

namespace Game {

class Gargola : public Villano {
public:
    explicit Gargola(const Engine::Vector2D& spawnPos);

    void setTexture(SDL_Texture* sheetTex);
    void update(float dt) override;
    void updateAndShoot(float dt,
                        const Engine::Vector2D& playerCenter,
                        std::vector<std::unique_ptr<Proyectil>>& projectiles);

    void render(SDL_Renderer* renderer, const SDL_Rect& screenRect) override;
    void renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha) override;

private:
    float m_shootTimer = 1.2f;
    float m_shootInterval = 2.3f;
    SDL_Texture* m_texture = nullptr;
    int m_cellW = 128;
    int m_cellH = 128;
};

} // namespace Game

#endif // GAME_GARGOLA_H