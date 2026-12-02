#include "TileMap.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>

namespace Game {

TileMap::TileMap(float tileSize)
    : m_tileSize(tileSize),
      m_unitScale(1.0f / tileSize) {}

bool TileMap::loadFromFile(const std::string& filePath,
                           SDL_Texture* scenarioTex,
                           SDL_Texture* ringTex,
                           SDL_Texture* collectiblesTex,
                           SDL_Texture* cockroachTex,
                           SDL_Texture* gargoyleTex,
                           SDL_Texture* wolfTex,
                           LevelSpawns& outSpawns) {
    m_scenarioTex = scenarioTex;
    m_ringTex = ringTex;

    int texW = 0;
    int texH = 0;
    if (m_scenarioTex) {
        SDL_QueryTexture(m_scenarioTex, nullptr, nullptr, &texW, &texH);
        m_scenCellW = texW / 5;
        m_scenCellH = texH;
    }
    if (m_ringTex) {
        SDL_QueryTexture(m_ringTex, nullptr, nullptr, &texW, &texH);
        m_ringCellW = texW / 2;
        m_ringCellH = texH;
    }

    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "[TileMap] No se pudo abrir el mapa: " << filePath << std::endl;
        return false;
    }

    m_grid.clear();
    m_ringSubGrid.clear();
    outSpawns.cucarachas.clear();
    outSpawns.gargolas.clear();
    outSpawns.loboSegador.reset();
    outSpawns.coleccionables.clear();
    outSpawns.totalCandies = 0;

    std::string line;
    int row = 0;
    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }
        std::istringstream iss(line);
        std::vector<int> rowData;
        int cell = 0;
        int col = 0;

        while (iss >> cell) {
            float worldX = static_cast<float>(col) * m_tileSize;
            float worldY = static_cast<float>(row) * m_tileSize;

            if (cell == 9) {
                outSpawns.sapoSpawn = Engine::Vector2D(worldX + 12.0f, worldY + 18.0f);
                rowData.push_back(0);
            } else if (cell == 10) {
                auto roach = std::make_unique<Cucaracha>(
                    Engine::Vector2D(worldX + 6.0f, worldY + (m_tileSize - 44.0f)),
                    42.0f
                );
                roach->setTexture(cockroachTex);
                outSpawns.cucarachas.push_back(std::move(roach));
                rowData.push_back(0);
            } else if (cell == 11) {
                auto gargoyle = std::make_unique<Gargola>(Engine::Vector2D(worldX, worldY));
                gargoyle->setTexture(gargoyleTex);
                outSpawns.gargolas.push_back(std::move(gargoyle));
                rowData.push_back(0);
            } else if (cell == 12) {
                auto item = std::make_unique<Coleccionable>(
                    Engine::Vector2D(worldX + 9.0f, worldY + 9.0f),
                    ColeccionableType::Espinaca
                );
                item->setTexture(collectiblesTex);
                outSpawns.coleccionables.push_back(std::move(item));
                rowData.push_back(0);
            } else if (cell == 13) {
                auto item = std::make_unique<Coleccionable>(
                    Engine::Vector2D(worldX + 9.0f, worldY + 9.0f),
                    ColeccionableType::Cinturon
                );
                item->setTexture(collectiblesTex);
                outSpawns.coleccionables.push_back(std::move(item));
                rowData.push_back(0);
            } else if (cell == 14) {
                auto item = std::make_unique<Coleccionable>(
                    Engine::Vector2D(worldX + 9.0f, worldY + 9.0f),
                    ColeccionableType::Caramelo
                );
                item->setTexture(collectiblesTex);
                outSpawns.coleccionables.push_back(std::move(item));
                outSpawns.totalCandies++;
                rowData.push_back(0);
            } else if (cell == 15) {
                auto door = std::make_unique<Coleccionable>(
                    Engine::Vector2D(worldX, worldY),
                    ColeccionableType::PuertaRing
                );
                door->setTexture(collectiblesTex);
                outSpawns.coleccionables.push_back(std::move(door));
                rowData.push_back(0);
            } else if (cell == 16) {
                outSpawns.loboSegador = std::make_unique<LoboSegador>(Engine::Vector2D(worldX, worldY));
                outSpawns.loboSegador->setTextures(wolfTex, gargoyleTex);
                rowData.push_back(0);
            } else if (col >= 20) {
                rowData.push_back(0);
            } else {
                rowData.push_back(cell);
            }

            ++col;
        }

        if (!rowData.empty()) {
            m_grid.push_back(std::move(rowData));
            ++row;
        }
    }

    buildRingSubGrid();
    return !m_grid.empty();
}

void TileMap::buildRingSubGrid() {
    constexpr int RING_SUB_ROWS = 12;
    constexpr int RING_SUB_COLS = 12;
    m_ringOriginX = 1624.0f;
    m_ringOriginY = 108.0f;
    m_ringSubTileSize = 28.0f;

    m_ringSubGrid.assign(RING_SUB_ROWS, std::vector<int>(RING_SUB_COLS, 6));
    for (int r = 0; r < RING_SUB_ROWS; ++r) {
        for (int c = 0; c < RING_SUB_COLS; ++c) {
            bool topOrBottom = (r == 0 || r == RING_SUB_ROWS - 1);
            bool leftOrRight = (c == 0 || c == RING_SUB_COLS - 1);
            if (topOrBottom && leftOrRight) {
                m_ringSubGrid[r][c] = 2;
            } else if (topOrBottom) {
                m_ringSubGrid[r][c] = 7;
            } else if (leftOrRight) {
                m_ringSubGrid[r][c] = 8;
            } else {
                m_ringSubGrid[r][c] = 6;
            }
        }
    }
}

bool TileMap::isSolidTile(int tileId) const {
    return (tileId == 1 || tileId == 2 || tileId == 3 ||
            tileId == 4 || tileId == 7 || tileId == 8);
}

void TileMap::render(SDL_Renderer* renderer, const Engine::Camera2D& camera) const {
    for (int r = 0; r < getRows(); ++r) {
        for (int c = 0; c < getCols(); ++c) {
            int tileId = m_grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
            if (tileId == 0) {
                continue;
            }

            float worldX = static_cast<float>(c) * m_tileSize;
            float worldY = static_cast<float>(r) * m_tileSize;
            SDL_Rect dst = camera.worldToScreenRect(worldX, worldY, m_tileSize, m_tileSize);

            if (tileId >= 1 && tileId <= 5 && m_scenarioTex) {
                int colIdx = tileId - 1;
                SDL_Rect src{colIdx * m_scenCellW, 0, m_scenCellW, m_scenCellH};
                SDL_RenderCopy(renderer, m_scenarioTex, &src, &dst);
            } else if (tileId == 17 && m_scenarioTex) {
                SDL_Rect src{4 * m_scenCellW, 0, m_scenCellW, m_scenCellH};
                SDL_RenderCopyEx(renderer, m_scenarioTex, &src, &dst, 0.0, nullptr, SDL_FLIP_VERTICAL);
            }
        }
    }

    for (size_t r = 0; r < m_ringSubGrid.size(); ++r) {
        for (size_t c = 0; c < m_ringSubGrid[r].size(); ++c) {
            int tileId = m_ringSubGrid[r][c];
            if (tileId == 0) {
                continue;
            }

            float worldX = m_ringOriginX + static_cast<float>(c) * m_ringSubTileSize;
            float worldY = m_ringOriginY + static_cast<float>(r) * m_ringSubTileSize;
            SDL_Rect dst = camera.worldToScreenRect(worldX, worldY, m_ringSubTileSize, m_ringSubTileSize);

            if (tileId == 2 && m_scenarioTex) {
                SDL_Rect src{1 * m_scenCellW, 0, m_scenCellW, m_scenCellH};
                SDL_RenderCopy(renderer, m_scenarioTex, &src, &dst);
            } else if (tileId == 6 && m_ringTex) {
                SDL_Rect src{0, 0, m_ringCellW, m_ringCellH};
                SDL_RenderCopy(renderer, m_ringTex, &src, &dst);
            } else if (tileId == 7 && m_ringTex) {
                SDL_Rect src{1 * m_ringCellW, 0, m_ringCellW, m_ringCellH};
                SDL_RenderCopy(renderer, m_ringTex, &src, &dst);
            } else if (tileId == 8 && m_ringTex) {
                SDL_Rect src{1 * m_ringCellW, 0, m_ringCellW, m_ringCellH};
                SDL_RenderCopyEx(renderer, m_ringTex, &src, &dst, 90.0, nullptr, SDL_FLIP_NONE);
            }
        }
    }
}

void TileMap::resolveHorizontalCollisions(Engine::AABB& box,
                                          Engine::Vector2D& position,
                                          Engine::Vector2D& velocity,
                                          bool canBreakMagma,
                                          int& brokenMagmaCount) {
    int minCol = std::max(0, static_cast<int>(std::floor(box.left() * m_unitScale)) - 1);
    int maxCol = std::min(getCols() - 1, static_cast<int>(std::floor(box.right() * m_unitScale)) + 1);
    int minRow = std::max(0, static_cast<int>(std::floor((box.top() + 2.0f) * m_unitScale)));
    int maxRow = std::min(getRows() - 1, static_cast<int>(std::floor((box.bottom() - 2.0f) * m_unitScale)));

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            int& tileId = m_grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
            if (!isSolidTile(tileId)) {
                continue;
            }

            Engine::AABB tileBox(
                static_cast<float>(c) * m_tileSize,
                static_cast<float>(r) * m_tileSize,
                m_tileSize,
                m_tileSize
            );

            if (!box.intersects(tileBox)) {
                continue;
            }

            if (tileId == 4 && canBreakMagma) {
                tileId = 0;
                brokenMagmaCount++;
                continue;
            }

            if (velocity.x > 0.0f) {
                position.x = tileBox.left() - box.w;
            } else if (velocity.x < 0.0f) {
                position.x = tileBox.right();
            } else {
                float overlapLeft = box.right() - tileBox.left();
                float overlapRight = tileBox.right() - box.left();
                position.x += (overlapLeft < overlapRight) ? -overlapLeft : overlapRight;
            }
            box.x = position.x;
            velocity.x = 0.0f;
        }
    }

    for (size_t r = 0; r < m_ringSubGrid.size(); ++r) {
        for (size_t c = 0; c < m_ringSubGrid[r].size(); ++c) {
            int tileId = m_ringSubGrid[r][c];
            if (!isSolidTile(tileId)) {
                continue;
            }

            Engine::AABB tileBox(
                m_ringOriginX + static_cast<float>(c) * m_ringSubTileSize,
                m_ringOriginY + static_cast<float>(r) * m_ringSubTileSize,
                m_ringSubTileSize,
                m_ringSubTileSize
            );

            if (!box.intersects(tileBox)) {
                continue;
            }

            if (velocity.x > 0.0f) {
                position.x = tileBox.left() - box.w;
            } else if (velocity.x < 0.0f) {
                position.x = tileBox.right();
            } else {
                float overlapLeft = box.right() - tileBox.left();
                float overlapRight = tileBox.right() - box.left();
                position.x += (overlapLeft < overlapRight) ? -overlapLeft : overlapRight;
            }
            box.x = position.x;
            velocity.x = 0.0f;
        }
    }
}

void TileMap::resolveVerticalCollisions(Engine::AABB& box,
                                        Engine::Vector2D& position,
                                        Engine::Vector2D& velocity,
                                        bool& isGrounded,
                                        bool canBreakMagma,
                                        int& brokenMagmaCount) {
    int minCol = std::max(0, static_cast<int>(std::floor((box.left() + 2.0f) * m_unitScale)));
    int maxCol = std::min(getCols() - 1, static_cast<int>(std::floor((box.right() - 2.0f) * m_unitScale)));
    int minRow = std::max(0, static_cast<int>(std::floor(box.top() * m_unitScale)) - 1);
    int maxRow = std::min(getRows() - 1, static_cast<int>(std::floor(box.bottom() * m_unitScale)) + 1);

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            int& tileId = m_grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
            if (!isSolidTile(tileId)) {
                continue;
            }

            Engine::AABB tileBox(
                static_cast<float>(c) * m_tileSize,
                static_cast<float>(r) * m_tileSize,
                m_tileSize,
                m_tileSize
            );

            if (!box.intersects(tileBox)) {
                continue;
            }

            if (tileId == 4 && canBreakMagma) {
                tileId = 0;
                brokenMagmaCount++;
                continue;
            }

            if (velocity.y > 0.0f) {
                position.y = tileBox.top() - box.h;
                isGrounded = true;
            } else if (velocity.y < 0.0f) {
                position.y = tileBox.bottom();
            } else {
                float overlapTop = box.bottom() - tileBox.top();
                float overlapBottom = tileBox.bottom() - box.top();
                if (overlapTop < overlapBottom) {
                    position.y = tileBox.top() - box.h;
                    isGrounded = true;
                } else {
                    position.y = tileBox.bottom();
                }
            }
            box.y = position.y;
            velocity.y = 0.0f;
        }
    }

    for (size_t r = 0; r < m_ringSubGrid.size(); ++r) {
        for (size_t c = 0; c < m_ringSubGrid[r].size(); ++c) {
            int tileId = m_ringSubGrid[r][c];
            if (!isSolidTile(tileId)) {
                continue;
            }

            Engine::AABB tileBox(
                m_ringOriginX + static_cast<float>(c) * m_ringSubTileSize,
                m_ringOriginY + static_cast<float>(r) * m_ringSubTileSize,
                m_ringSubTileSize,
                m_ringSubTileSize
            );

            if (!box.intersects(tileBox)) {
                continue;
            }

            if (velocity.y > 0.0f) {
                position.y = tileBox.top() - box.h;
                isGrounded = true;
            } else if (velocity.y < 0.0f) {
                position.y = tileBox.bottom();
            } else {
                float overlapTop = box.bottom() - tileBox.top();
                float overlapBottom = tileBox.bottom() - box.top();
                if (overlapTop < overlapBottom) {
                    position.y = tileBox.top() - box.h;
                    isGrounded = true;
                } else {
                    position.y = tileBox.bottom();
                }
            }
            box.y = position.y;
            velocity.y = 0.0f;
        }
    }
}

bool TileMap::overlapsSolidTile(const Engine::AABB& box, bool ignoreMagma) const {
    int minCol = std::max(0, static_cast<int>(std::floor((box.left() + 1.0f) * m_unitScale)));
    int maxCol = std::min(getCols() - 1, static_cast<int>(std::floor((box.right() - 1.0f) * m_unitScale)));
    int minRow = std::max(0, static_cast<int>(std::floor((box.top() + 1.0f) * m_unitScale)));
    int maxRow = std::min(getRows() - 1, static_cast<int>(std::floor((box.bottom() - 1.0f) * m_unitScale)));

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            int tileId = m_grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
            if (!isSolidTile(tileId)) {
                continue;
            }
            if (ignoreMagma && tileId == 4) {
                continue;
            }
            Engine::AABB tileBox(
                static_cast<float>(c) * m_tileSize,
                static_cast<float>(r) * m_tileSize,
                m_tileSize,
                m_tileSize
            );
            if (box.intersects(tileBox)) {
                return true;
            }
        }
    }

    for (size_t r = 0; r < m_ringSubGrid.size(); ++r) {
        for (size_t c = 0; c < m_ringSubGrid[r].size(); ++c) {
            int tileId = m_ringSubGrid[r][c];
            if (!isSolidTile(tileId)) {
                continue;
            }
            Engine::AABB tileBox(
                m_ringOriginX + static_cast<float>(c) * m_ringSubTileSize,
                m_ringOriginY + static_cast<float>(r) * m_ringSubTileSize,
                m_ringSubTileSize,
                m_ringSubTileSize
            );
            if (box.intersects(tileBox)) {
                return true;
            }
        }
    }
    return false;
}

bool TileMap::checkSpikeHazard(const Engine::AABB& box) const {
    int minCol = std::max(0, static_cast<int>(std::floor(box.left() * m_unitScale)));
    int maxCol = std::min(getCols() - 1, static_cast<int>(std::floor(box.right() * m_unitScale)));
    int minRow = std::max(0, static_cast<int>(std::floor(box.top() * m_unitScale)));
    int maxRow = std::min(getRows() - 1, static_cast<int>(std::floor(box.bottom() * m_unitScale)));

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            int tileId = m_grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
            if (tileId == 5) {
                Engine::AABB spikeBox(
                    static_cast<float>(c) * m_tileSize + 10.0f,
                    static_cast<float>(r) * m_tileSize + 24.0f,
                    m_tileSize - 20.0f,
                    m_tileSize - 24.0f
                );
                if (box.intersects(spikeBox)) {
                    return true;
                }
            } else if (tileId == 17) {
                Engine::AABB stalactiteBox(
                    static_cast<float>(c) * m_tileSize + 10.0f,
                    static_cast<float>(r) * m_tileSize,
                    m_tileSize - 20.0f,
                    34.0f
                );
                if (box.intersects(stalactiteBox)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool TileMap::checkProjectileCollision(const Engine::AABB& box) const {
    int minCol = std::max(0, static_cast<int>(std::floor(box.left() * m_unitScale)));
    int maxCol = std::min(getCols() - 1, static_cast<int>(std::floor(box.right() * m_unitScale)));
    int minRow = std::max(0, static_cast<int>(std::floor(box.top() * m_unitScale)));
    int maxRow = std::min(getRows() - 1, static_cast<int>(std::floor(box.bottom() * m_unitScale)));

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            int tileId = m_grid[static_cast<size_t>(r)][static_cast<size_t>(c)];
            if (isSolidTile(tileId)) {
                Engine::AABB tileBox(
                    static_cast<float>(c) * m_tileSize,
                    static_cast<float>(r) * m_tileSize,
                    m_tileSize,
                    m_tileSize
                );
                if (box.intersects(tileBox)) {
                    return true;
                }
            }
        }
    }

    for (size_t r = 0; r < m_ringSubGrid.size(); ++r) {
        for (size_t c = 0; c < m_ringSubGrid[r].size(); ++c) {
            int tileId = m_ringSubGrid[r][c];
            if (!isSolidTile(tileId)) {
                continue;
            }
            Engine::AABB tileBox(
                m_ringOriginX + static_cast<float>(c) * m_ringSubTileSize,
                m_ringOriginY + static_cast<float>(r) * m_ringSubTileSize,
                m_ringSubTileSize,
                m_ringSubTileSize
            );
            if (box.intersects(tileBox)) {
                return true;
            }
        }
    }
    return false;
}

}