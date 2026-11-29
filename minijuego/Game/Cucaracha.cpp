#include "Cucaracha.h"
#include <cmath>

namespace Game {

Cucaracha::Cucaracha(const Engine::Vector2D& spawnPos, float patrolDistance)
    : Villano(spawnPos, Engine::Vector2D(44.0f, 36.0f), 1),
      m_startX(spawnPos.x),
      m_patrolDistance(patrolDistance) {
    m_velocity = Engine::Vector2D(m_moveSpeed, 0.0f);
}

void Cucaracha::setTexture(SDL_Texture* sheetTex) {
    m_texture = sheetTex;
    if (m_texture) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(m_texture, nullptr, nullptr, &texW, &texH);
        m_cellW = texW / 4;
        m_cellH = texH / 2;
    }
}

void Cucaracha::setArenaMode(float minX, float minY, float maxX, float maxY, const Engine::Vector2D& vel2D) {
    m_arenaMode = true;
    m_arenaMinX = minX;
    m_arenaMinY = minY;
    m_arenaMaxX = maxX;
    m_arenaMaxY = maxY;
    // Escala pequena exclusivamente en el ring final (50% de su tamano normal)
    setScale(0.50f);
    m_velocity = vel2D;
    m_direction = (vel2D.x >= 0.0f) ? 1 : -1;
}

void Cucaracha::triggerVictoryDeath() {
    m_victoryDying = true;
    m_defeated = true;
    m_velocity = Engine::Vector2D(0.0f, 0.0f);
    m_defeatTimer = 0.0f;
}

void Cucaracha::update(float dt) {
    if (!m_active) {
        return;
    }

    if (m_defeated) {
        m_defeatTimer += dt;
        if (!m_victoryDying && m_defeatTimer >= 0.45f) {
            m_active = false;
        }
        return;
    }

    float scaledW = m_baseSize.x * m_scale;
    float scaledH = m_baseSize.y * m_scale;

    if (m_arenaMode) {
        m_position += m_velocity * dt;

        if (m_position.x < m_arenaMinX) {
            m_position.x = m_arenaMinX;
            m_velocity.x = std::abs(m_velocity.x);
        } else if (m_position.x + scaledW > m_arenaMaxX) {
            m_position.x = m_arenaMaxX - scaledW;
            m_velocity.x = -std::abs(m_velocity.x);
        }

        if (m_position.y < m_arenaMinY) {
            m_position.y = m_arenaMinY;
            m_velocity.y = std::abs(m_velocity.y);
        } else if (m_position.y + scaledH > m_arenaMaxY) {
            m_position.y = m_arenaMaxY - scaledH;
            m_velocity.y = -std::abs(m_velocity.y);
        }

        m_direction = (m_velocity.x >= 0.0f) ? 1 : -1;
    } else {
        m_velocity.x = static_cast<float>(m_direction) * m_moveSpeed;
        m_position.x += m_velocity.x * dt;

        if (m_position.x >= m_startX + m_patrolDistance) {
            m_position.x = m_startX + m_patrolDistance;
            m_direction = -1;
        } else if (m_position.x <= m_startX) {
            m_position.x = m_startX;
            m_direction = 1;
        }
    }

    updateWorldMatrix();

    float frameStep = m_arenaMode ? 0.16f : 0.11f;
    m_animTimer += dt;
    if (m_animTimer >= frameStep) {
        m_animFrame = (m_animFrame + 1) % 4;
        m_animTimer = 0.0f;
    }
}

void Cucaracha::render(SDL_Renderer* renderer, const SDL_Rect& screenRect) {
    if (!m_texture || !m_active) {
        return;
    }

    SDL_Rect groundedRect{
        screenRect.x - (m_arenaMode ? 1 : 2),
        screenRect.y + (m_arenaMode ? 2 : 7),
        screenRect.w + (m_arenaMode ? 2 : 4),
        screenRect.h + (m_arenaMode ? 1 : 2)
    };

    int row = m_defeated ? 1 : 0;
    int col = m_defeated ? 1 : (m_animFrame % 4);
    SDL_Rect src{col * m_cellW, row * m_cellH, m_cellW, m_cellH};
    SDL_RendererFlip flip = (m_direction > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_RenderCopyEx(renderer, m_texture, &src, &groundedRect, 0.0, nullptr, flip);
}

void Cucaracha::renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha) {
    if (!m_active) {
        return;
    }
    Engine::Vector2D interpPos = getInterpolatedPosition(alpha);
    SDL_Rect dst = camera.worldToScreenRect(interpPos.x,
                                            interpPos.y,
                                            m_baseSize.x * m_scale,
                                            m_baseSize.y * m_scale);
    render(renderer, dst);
}

} // namespace Game