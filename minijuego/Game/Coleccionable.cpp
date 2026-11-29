#include "Coleccionable.h"
#include <cmath>

namespace Game {

Coleccionable::Coleccionable(const Engine::Vector2D& pos, ColeccionableType type)
    : Entity(pos, (type == ColeccionableType::PuertaRing)
                      ? Engine::Vector2D(64.0f, 64.0f)
                      : Engine::Vector2D(46.0f, 46.0f)),
      m_type(type) {}

void Coleccionable::setTexture(SDL_Texture* sheetTex) {
    m_texture = sheetTex;
    if (m_texture) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(m_texture, nullptr, nullptr, &texW, &texH);
        m_cellW = texW / 4;
        m_cellH = texH;
    }
}

void Coleccionable::update(float dt) {
    if (!m_active) {
        return;
    }

    if (m_type != ColeccionableType::PuertaRing) {
        m_bobTimer += dt * 4.0f;
        m_bobOffset = std::sin(m_bobTimer) * 4.0f;
    }
    updateWorldMatrix();
}

void Coleccionable::render(SDL_Renderer* renderer, const SDL_Rect& screenRect) {
    if (!m_texture || !m_active) {
        return;
    }
    int col = static_cast<int>(m_type);
    SDL_Rect src{col * m_cellW, 0, m_cellW, m_cellH};
    SDL_RenderCopy(renderer, m_texture, &src, &screenRect);
}

void Coleccionable::renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha) {
    if (!m_active) {
        return;
    }
    Engine::Vector2D interpPos = getInterpolatedPosition(alpha);
    SDL_Rect dst = camera.worldToScreenRect(
        interpPos.x,
        interpPos.y + m_bobOffset,
        m_baseSize.x,
        m_baseSize.y
    );
    render(renderer, dst);
}

} // namespace Game