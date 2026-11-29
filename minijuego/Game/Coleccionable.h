#ifndef GAME_COLECCIONABLE_H
#define GAME_COLECCIONABLE_H

#include "Entity.h"
#include "../Engine/Camera2D.h"

namespace Game {

enum class ColeccionableType {
    PuertaRing = 0,
    Cinturon   = 1,
    Espinaca   = 2,
    Caramelo   = 3
};

class Coleccionable : public Entity {
public:
    Coleccionable(const Engine::Vector2D& pos, ColeccionableType type);

    void update(float dt) override;
    void render(SDL_Renderer* renderer, const SDL_Rect& screenRect) override;

    void setTexture(SDL_Texture* sheetTex);
    void renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha);

    ColeccionableType getType() const { return m_type; }

private:
    ColeccionableType m_type;
    float m_bobTimer = 0.0f;
    float m_bobOffset = 0.0f;
    SDL_Texture* m_texture = nullptr;
    int m_cellW = 128;
    int m_cellH = 128;
};

} // namespace Game

#endif // GAME_COLECCIONABLE_H