#include "LoboSegador.h"
#include <algorithm>
#include <cmath>

namespace Game {

namespace {
constexpr float ATTACK_INTERVAL = 3.0f;
constexpr float ROAR_DURATION = 0.85f;
constexpr float FIREBALL_SPEED = 128.0f;
constexpr float PI_F = 3.14159265358979323846f;
} // namespace

LoboSegador::LoboSegador(const Engine::Vector2D& spawnPos)
    : Villano(spawnPos, Engine::Vector2D(44.0f, 44.0f), 5) {
    m_chaseSpeed = 84.0f;
}

void LoboSegador::setTextures(SDL_Texture* wolfSheet, SDL_Texture* skullSheet) {
    m_wolfTexture = wolfSheet;
    m_skullTexture = skullSheet;
    if (m_wolfTexture) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(m_wolfTexture, nullptr, nullptr, &texW, &texH);
        m_cellW = texW / 4;
        m_cellH = texH / 5;
    }
}

void LoboSegador::setArenaBounds(float minX, float minY, float maxX, float maxY) {
    m_hasArenaBounds = true;
    m_arenaMinX = minX;
    m_arenaMinY = minY;
    m_arenaMaxX = maxX;
    m_arenaMaxY = maxY;
    clampToArena();
}

void LoboSegador::clampToArena() {
    if (!m_hasArenaBounds) {
        return;
    }
    float maxPosX = m_arenaMaxX - m_baseSize.x;
    float maxPosY = m_arenaMaxY - m_baseSize.y;
    m_position.x = std::clamp(m_position.x, m_arenaMinX, maxPosX);
    m_position.y = std::clamp(m_position.y, m_arenaMinY, maxPosY);
}

void LoboSegador::update(float dt) {
    if (!m_active) {
        return;
    }
    m_position += m_velocity * dt;
    clampToArena();
    updateWorldMatrix();
}

void LoboSegador::updateBossAI(float dt,
                               const Engine::Vector2D& playerCenter,
                               std::vector<std::unique_ptr<Proyectil>>& projectiles) {
    if (!m_active || m_defeated) {
        return;
    }

    if (m_isRoaring) {
        m_velocity = Engine::Vector2D(0.0f, 0.0f);
        m_animRow = 4;
        m_animTimer += dt;
        if (m_animTimer >= 0.14f) {
            m_animFrame = (m_animFrame + 1) % 4;
            m_animTimer = 0.0f;
        }

        m_roarDurationTimer -= dt;
        if (m_roarDurationTimer <= 0.0f) {
            m_isRoaring = false;
            m_attackCycleTimer = 0.0f;
        }
        return;
    }

    m_attackCycleTimer += dt;
    if (m_attackCycleTimer >= ATTACK_INTERVAL) {
        m_isRoaring = true;
        m_roarDurationTimer = ROAR_DURATION;
        m_velocity = Engine::Vector2D(0.0f, 0.0f);
        m_animRow = 4;
        m_animFrame = 0;
        fireRadial8Directions(projectiles);
        return;
    }

    Engine::Vector2D myCenter = getAABB().center();
    Engine::Vector2D toPlayer = (playerCenter - myCenter).normalized();
    m_velocity = toPlayer * m_chaseSpeed;
    m_position += m_velocity * dt;
    clampToArena();
    updateWorldMatrix();

    if (std::abs(toPlayer.x) > std::abs(toPlayer.y)) {
        m_animRow = (toPlayer.x >= 0.0f) ? 0 : 1;
    } else {
        m_animRow = (toPlayer.y < 0.0f) ? 2 : 3;
    }

    m_animTimer += dt;
    if (m_animTimer >= 0.15f) {
        m_animFrame = (m_animFrame + 1) % 4;
        m_animTimer = 0.0f;
    }
}

void LoboSegador::updateVictoryRage(float dt) {
    m_velocity = Engine::Vector2D(0.0f, 0.0f);
    m_animRow = 4;
    m_animTimer += dt;
    if (m_animTimer >= 0.12f) {
        m_animFrame = (m_animFrame + 1) % 4;
        m_animTimer = 0.0f;
    }
}

void LoboSegador::fireRadial8Directions(std::vector<std::unique_ptr<Proyectil>>& projectiles) {
    Engine::Vector2D center = getAABB().center();

    for (int i = 0; i < 8; ++i) {
        float angleRad = static_cast<float>(i) * (PI_F / 4.0f);
        Engine::Vector2D dir(std::cos(angleRad), std::sin(angleRad));
        Engine::Vector2D spawnPos(center.x - 8.0f, center.y - 8.0f);

        auto fireball = std::make_unique<Proyectil>(spawnPos, dir * FIREBALL_SPEED, 4.5f);
        fireball->setBaseSize(Engine::Vector2D(16.0f, 16.0f));
        fireball->setTexture(m_skullTexture);
        projectiles.push_back(std::move(fireball));
    }
}

void LoboSegador::resetBoss(const Engine::Vector2D& spawnPos) {
    m_hp = 5;
    m_defeated = false;
    m_active = true;
    m_isRoaring = false;
    m_attackCycleTimer = 0.0f;
    m_roarDurationTimer = 0.0f;
    m_animRow = 3;
    m_animFrame = 0;
    m_velocity = Engine::Vector2D(0.0f, 0.0f);
    m_position = spawnPos;
    m_prevPosition = spawnPos;
    clampToArena();
    updateWorldMatrix();
}

void LoboSegador::render(SDL_Renderer* renderer, const SDL_Rect& screenRect) {
    if (!m_wolfTexture || !m_active) {
        return;
    }
    SDL_Rect visualRect{
        screenRect.x - 6,
        screenRect.y - 6,
        screenRect.w + 12,
        screenRect.h + 12
    };
    SDL_Rect src{m_animFrame * m_cellW, m_animRow * m_cellH, m_cellW, m_cellH};
    SDL_RenderCopy(renderer, m_wolfTexture, &src, &visualRect);
}

void LoboSegador::renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha) {
    if (!m_active) {
        return;
    }
    Engine::Vector2D interpPos = getInterpolatedPosition(alpha);
    SDL_Rect dst = camera.worldToScreenRect(interpPos.x, interpPos.y, m_baseSize.x, m_baseSize.y);
    render(renderer, dst);
}

} // namespace Game