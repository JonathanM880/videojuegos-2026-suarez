#ifndef GAME_TILEMAP_H
#define GAME_TILEMAP_H

#include "../Engine/AABB.h"
#include "../Engine/Camera2D.h"
#include "../Engine/Vector2D.h"
#include "Coleccionable.h"
#include "Cucaracha.h"
#include "Gargola.h"
#include "LoboSegador.h"
#include <SDL.h>
#include <memory>
#include <string>
#include <vector>

namespace Game {

struct LevelSpawns {
    Engine::Vector2D sapoSpawn{128.0f, 576.0f};
    std::vector<std::unique_ptr<Cucaracha>> cucarachas;
    std::vector<std::unique_ptr<Gargola>> gargolas;
    std::unique_ptr<LoboSegador> loboSegador;
    std::vector<std::unique_ptr<Coleccionable>> coleccionables;
    int totalCandies = 0;
};

class TileMap {
public:
    TileMap(float tileSize = 64.0f);

    bool loadFromFile(const std::string& filePath,
                      SDL_Texture* scenarioTex,
                      SDL_Texture* ringTex,
                      SDL_Texture* collectiblesTex,
                      SDL_Texture* cockroachTex,
                      SDL_Texture* gargoyleTex,
                      SDL_Texture* wolfTex,
                      LevelSpawns& outSpawns);

    void render(SDL_Renderer* renderer, const Engine::Camera2D& camera) const;

    void resolveHorizontalCollisions(Engine::AABB& box,
                                     Engine::Vector2D& position,
                                     Engine::Vector2D& velocity,
                                     bool canBreakMagma,
                                     int& brokenMagmaCount);

    void resolveVerticalCollisions(Engine::AABB& box,
                                   Engine::Vector2D& position,
                                   Engine::Vector2D& velocity,
                                   bool& isGrounded,
                                   bool canBreakMagma,
                                   int& brokenMagmaCount);

    bool overlapsSolidTile(const Engine::AABB& box, bool ignoreMagma = false) const;
    bool checkSpikeHazard(const Engine::AABB& box) const;
    bool checkProjectileCollision(const Engine::AABB& box) const;

    float getTileSize() const { return m_tileSize; }
    float getUnitScale() const { return m_unitScale; }
    int getRows() const { return static_cast<int>(m_grid.size()); }
    int getCols() const { return m_grid.empty() ? 0 : static_cast<int>(m_grid[0].size()); }
    float getWorldWidth() const { return static_cast<float>(getCols()) * m_tileSize; }
    float getWorldHeight() const { return static_cast<float>(getRows()) * m_tileSize; }

private:
    bool isSolidTile(int tileId) const;
    void buildRingSubGrid();

    float m_tileSize = 64.0f;
    float m_unitScale = 1.0f / 64.0f;
    std::vector<std::vector<int>> m_grid;

    float m_ringOriginX = 1624.0f;
    float m_ringOriginY = 108.0f;
    float m_ringSubTileSize = 28.0f;
    std::vector<std::vector<int>> m_ringSubGrid;

    SDL_Texture* m_scenarioTex = nullptr;
    SDL_Texture* m_ringTex = nullptr;
    int m_scenCellW = 128;
    int m_scenCellH = 128;
    int m_ringCellW = 128;
    int m_ringCellH = 128;
};

}

#endif