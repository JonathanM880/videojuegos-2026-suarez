#include "Gargola.h"

namespace Game {

Gargola::Gargola(const Engine::Vector2D& spawnPos)
    : Villano(spawnPos, Engine::Vector2D(64.0f, 64.0f), 999) {
    m_facingLeft = true;
}

void Gargola::setTexture(SDL_Texture* sheetTex) {
    m_texture = sheetTex;
    if (m_texture) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(m_texture, nullptr, nullptr, &texW, &texH);
        m_cellW = texW / 2;
        m_cellH = texH;
    }
}

void Gargola::update(float dt) {
    if (!m_active) {
        return;
    }
    m_shootTimer += dt;
    updateWorldMatrix();
}

void Gargola::updateAndShoot(float dt,
                             const Engine::Vector2D& playerCenter,
                             std::vector<std::unique_ptr<Proyectil>>& projectiles) {
    if (!m_active) {
        return;
    }

    Engine::Vector2D myCenter = getAABB().center();
    m_facingLeft = (playerCenter.x <= myCenter.x);

    m_shootTimer += dt;
    if (m_shootTimer >= m_shootInterval) {
        m_shootTimer = 0.0f;
        float dirX = m_facingLeft ? -1.0f : 1.0f;
        Engine::Vector2D spawnProj(
            myCenter.x + (dirX * 26.0f) - 15.0f,
            myCenter.y - 16.0f
        );
        auto proj = std::make_unique<Proyectil>(
            spawnProj,
            Engine::Vector2D(dirX * 215.0f, 0.0f),
            3.5f
        );
        proj->setTexture(m_texture);
        projectiles.push_back(std::move(proj));
    }
}

void Gargola::render(SDL_Renderer* renderer, const SDL_Rect& screenRect) {
    if (!m_texture || !m_active) {
        return;
    }
    SDL_Rect src{0, 0, m_cellW, m_cellH};
    SDL_RendererFlip flip = m_facingLeft ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
    SDL_RenderCopyEx(renderer, m_texture, &src, &screenRect, 0.0, nullptr, flip);
}

void Gargola::renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha) {
    if (!m_active) {
        return;
    }
    Engine::Vector2D interpPos = getInterpolatedPosition(alpha);
    SDL_Rect dst = camera.worldToScreenRect(interpPos.x, interpPos.y, m_baseSize.x, m_baseSize.y);
    render(renderer, dst);
}

} // namespace Game