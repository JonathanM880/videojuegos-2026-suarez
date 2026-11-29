#ifndef GAME_GAME_H
#define GAME_GAME_H

#include "../Engine/Camera2D.h"
#include "../Engine/ResourceManager.h"
#include "Sapo.h"
#include "TileMap.h"
#include <SDL.h>
#include <memory>
#include <string>

namespace Game {

enum class GameState {
    MainMenu,
    Playing,
    InfoModal,
    Paused,
    Dying,
    VictoryOutro,
    Victory,
    GameOver
};

enum class InfoModalKind {
    None,
    SpinachTutorial,
    BeltObtained,
    BossIntro
};

class Game {
public:
    Game();
    ~Game();

    bool init();
    void run();
    void shutdown();

private:
    void processEvents();
    void updateFixed(float dt);
    void render(float alpha);

    void resetLevel();
    void enterRingArena();
    void spawnRingCockroach();

    void renderMainMenu();
    void renderGameplay(float alpha);
    void renderHUD();
    void renderInfoModalOverlay();
    void renderPauseOverlay();
    void renderEndScreen(bool victory);

    void drawText(const std::string& text,
                  TTF_Font* font,
                  SDL_Color color,
                  int x,
                  int y,
                  bool centered = false,
                  bool shadow = true);

    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_renderer = nullptr;
    std::unique_ptr<Engine::ResourceManager> m_resources;
    std::unique_ptr<Engine::Camera2D> m_camera;
    std::unique_ptr<TileMap> m_tileMap;
    std::unique_ptr<Sapo> m_sapo;
    LevelSpawns m_spawns;
    std::vector<std::unique_ptr<Proyectil>> m_projectiles;

    bool m_running = false;
    GameState m_state = GameState::MainMenu;
    InfoModalKind m_modalKind = InfoModalKind::None;
    int m_menuSelection = 0;

    int m_fpsDelayMs = 0;
    float m_measuredFps = 60.0f;

    int m_candiesCollected = 0;
    bool m_inRing = false;
    float m_ringSurvivalTimer = 25.0f;
    float m_ringRoachSpawnTimer = 0.0f;
    int m_ringRoachSpawnCount = 0;
    float m_victoryOutroTimer = 0.0f;
    std::string m_statusBanner;
    float m_bannerTimer = 0.0f;

    bool m_qPressed = false;
    bool m_ePressed = false;
};

} // namespace Game

#endif // GAME_GAME_H