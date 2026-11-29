#ifndef GAME_SAPO_H
#define GAME_SAPO_H

#include "Entity.h"
#include "../Engine/Camera2D.h"

namespace Game {

enum class ScaleState {
    Normal,
    Small,
    Giant
};

class Sapo : public Entity {
public:
    explicit Sapo(const Engine::Vector2D& spawnPos);

    void handleInput(const Uint8* keyState, bool qPressed, bool ePressed, float dt);
    void update(float dt) override;
    void updateDeathAnimation(float dt);
    void render(SDL_Renderer* renderer, const SDL_Rect& screenRect) override;

    void setTextures(SDL_Texture* moveSheet, SDL_Texture* jumpSheet, SDL_Texture* beltTex);
    void renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha);
    void renderKnockedOutPose(SDL_Renderer* renderer, const SDL_Rect& dstRect);

    void setGrounded(bool grounded) { m_isGrounded = grounded; }
    bool isGrounded() const { return m_isGrounded; }

    void setTopDownMode(bool topDown);
    bool isTopDownMode() const { return m_topDownMode; }

    void unlockSpinach();
    bool hasSpinach() const { return m_hasSpinach; }
    ScaleState getScaleState() const { return m_scaleState; }
    bool isGiant() const { return m_scaleState == ScaleState::Giant; }

    bool canSafelySetScale(ScaleState targetState, Engine::AABB& outTestBox) const;
    void commitScaleState(ScaleState newState);

    void equipBelt();
    bool hasBelt() const { return m_hasBelt; }

    void addScore(int points) { m_score += points; }
    int getScore() const { return m_score; }

    void takeDamage(int amount = 1);
    void triggerInstantDeath();
    int getHP() const { return m_hp; }
    int getMaxHP() const { return m_maxHp; }
    bool isInvulnerable() const { return m_invulnerableTimer > 0.0f; }
    bool isDeathAnimationFinished() const { return m_deathFinished; }

    void bounceUp(float impulse = -360.0f);
    void resetState(const Engine::Vector2D& spawnPos);

private:
    float getScaleFactorFor(ScaleState state) const;
    void updateBeltHierarchy();

    int m_hp = 3;
    int m_maxHp = 3;
    int m_score = 0;

    bool m_isGrounded = false;
    bool m_topDownMode = false;
    bool m_hasSpinach = false;
    bool m_hasBelt = false;
    bool m_facingLeft = false;

    ScaleState m_scaleState = ScaleState::Normal;
    float m_visualScale = 1.0f;
    float m_invulnerableTimer = 0.0f;

    float m_animTimer = 0.0f;
    int m_animFrame = 0;
    int m_animRow = 2;
    int m_animColOffset = 0;
    bool m_useJumpSheet = false;

    float m_deathTimer = 0.0f;
    int m_deathStep = 0;
    bool m_deathFinished = false;

    Engine::Matrix3x3 m_beltWorldMatrix;
    float m_dotTelemetryTimer = 0.0f;

    SDL_Texture* m_moveTexture = nullptr;
    SDL_Texture* m_jumpTexture = nullptr;
    SDL_Texture* m_beltTexture = nullptr;
    int m_moveCellW = 128;
    int m_moveCellH = 128;
    int m_jumpCellW = 128;
    int m_jumpCellH = 128;
    int m_beltCellW = 128;
    int m_beltCellH = 128;
};

} // namespace Game

#endif // GAME_SAPO_H