#ifndef GAME_LOBOSEGADOR_H
#define GAME_LOBOSEGADOR_H

#include "Villano.h"
#include "Proyectil.h"
#include "../Engine/Camera2D.h"
#include <memory>
#include <vector>

namespace Game {

class LoboSegador : public Villano {
public:
    explicit LoboSegador(const Engine::Vector2D& spawnPos);

    void setTextures(SDL_Texture* wolfSheet, SDL_Texture* skullSheet);
    void setArenaBounds(float minX, float minY, float maxX, float maxY);

    void update(float dt) override;
    void updateBossAI(float dt,
                      const Engine::Vector2D& playerCenter,
                      std::vector<std::unique_ptr<Proyectil>>& projectiles);
    void updateVictoryRage(float dt);
    void render(SDL_Renderer* renderer, const SDL_Rect& screenRect) override;
    void renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha);

    void resetBoss(const Engine::Vector2D& spawnPos);

private:
    void fireRadial8Directions(std::vector<std::unique_ptr<Proyectil>>& projectiles);
    void clampToArena();

    float m_chaseSpeed = 88.0f;
    float m_attackCycleTimer = 0.0f;
    float m_roarDurationTimer = 0.0f;
    bool m_isRoaring = false;

    bool m_hasArenaBounds = false;
    float m_arenaMinX = 0.0f;
    float m_arenaMinY = 0.0f;
    float m_arenaMaxX = 0.0f;
    float m_arenaMaxY = 0.0f;

    float m_animTimer = 0.0f;
    int m_animFrame = 0;
    int m_animRow = 3;

    SDL_Texture* m_wolfTexture = nullptr;
    SDL_Texture* m_skullTexture = nullptr;
    int m_cellW = 128;
    int m_cellH = 128;
};

} // namespace Game

#endif // GAME_LOBOSEGADOR_H