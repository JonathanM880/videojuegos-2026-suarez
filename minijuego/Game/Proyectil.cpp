#include "Proyectil.h"
#include <cmath>

namespace Game {

namespace {
constexpr double PI_D = 3.14159265358979323846;
}

Proyectil::Proyectil(const Engine::Vector2D& pos, const Engine::Vector2D& velocity, float lifeTime)
    : Entity(pos, Engine::Vector2D(34.0f, 34.0f)),
      m_lifeTimer(lifeTime) {
    m_velocity = velocity;
    if (m_velocity.lengthSquared() > 0.001f) {
        // El sprite del craneo mira hacia la izquierda por defecto (-1, 0)
        double rad = std::atan2(static_cast<double>(-m_velocity.y), static_cast<double>(-m_velocity.x));
        m_angleDeg = rad * (180.0 / PI_D);
    }
}

void Proyectil::setTexture(SDL_Texture* sheetTex) {
    m_texture = sheetTex;
    if (m_texture) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(m_texture, nullptr, nullptr, &texW, &texH);
        m_cellW = texW / 2;
        m_cellH = texH;
    }
}

void Proyectil::update(float dt) {
    if (!m_active) {
        return;
    }

    m_position += m_velocity * dt;
    updateWorldMatrix();

    m_lifeTimer -= dt;
    if (m_lifeTimer <= 0.0f) {
        m_active = false;
    }
}

void Proyectil::render(SDL_Renderer* renderer, const SDL_Rect& screenRect) {
    if (!m_texture || !m_active) {
        return;
    }
    // Columna 1 de villano_estatico_gargola_sprite_sheet.png es el craneo en llamas
    SDL_Rect src{1 * m_cellW, 0, m_cellW, m_cellH};
    SDL_RenderCopyEx(renderer, m_texture, &src, &screenRect, m_angleDeg, nullptr, SDL_FLIP_NONE);
}

void Proyectil::renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha) {
    if (!m_active) {
        return;
    }
    Engine::Vector2D interpPos = getInterpolatedPosition(alpha);
    SDL_Rect dst = camera.worldToScreenRect(interpPos.x, interpPos.y, m_baseSize.x, m_baseSize.y);
    render(renderer, dst);
}

} // namespace Game