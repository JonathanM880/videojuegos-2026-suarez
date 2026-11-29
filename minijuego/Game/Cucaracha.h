#ifndef GAME_CUCARACHA_H
#define GAME_CUCARACHA_H

#include "Villano.h"
#include "../Engine/Camera2D.h"

namespace Game {

class Cucaracha : public Villano {
public:
    Cucaracha(const Engine::Vector2D& spawnPos, float patrolDistance = 64.0f);

    void setTexture(SDL_Texture* sheetTex);
    void setArenaMode(float minX, float minY, float maxX, float maxY, const Engine::Vector2D& vel2D);
    void triggerVictoryDeath();

    void update(float dt) override;
    void render(SDL_Renderer* renderer, const SDL_Rect& screenRect) override;
    void renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha);

private:
    float m_startX = 0.0f;
    float m_patrolDistance = 64.0f;
    float m_moveSpeed = 85.0f;
    int m_direction = 1;

    bool m_arenaMode = false;
    float m_arenaMinX = 0.0f;
    float m_arenaMinY = 0.0f;
    float m_arenaMaxX = 0.0f;
    float m_arenaMaxY = 0.0f;
    bool m_victoryDying = false;

    float m_animTimer = 0.0f;
    int m_animFrame = 0;
    float m_defeatTimer = 0.0f;

    SDL_Texture* m_texture = nullptr;
    int m_cellW = 128;
    int m_cellH = 128;
};

} // namespace Game

#endif // GAME_CUCARACHA_H