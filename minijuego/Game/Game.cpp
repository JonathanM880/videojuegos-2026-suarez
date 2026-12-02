#include "Game.h"
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>

namespace Game {

namespace {
constexpr int LOGICAL_WIDTH = 1024;
constexpr int LOGICAL_HEIGHT = 576;
constexpr float CAVERN_WIDTH = 1280.0f;
constexpr float CAVERN_HEIGHT = 768.0f;
constexpr float RING_ORIGIN_X = 1280.0f;
constexpr float RING_WIDTH = 1024.0f;
constexpr float RING_HEIGHT = 576.0f;
constexpr float WORLD_WIDTH = 2304.0f;
constexpr float WORLD_HEIGHT = 768.0f;
constexpr float MS_PER_UPDATE = 16.666f;
constexpr float FIXED_DT = MS_PER_UPDATE / 1000.0f;
constexpr float RING_SURVIVAL_GOAL = 25.0f;
constexpr float RING_ROACH_INTERVAL = 5.0f;

constexpr float SQUARE_RING_MIN_X = 1652.0f;
constexpr float SQUARE_RING_MAX_X = 1932.0f;
constexpr float SQUARE_RING_MIN_Y = 136.0f;
constexpr float SQUARE_RING_MAX_Y = 416.0f;

Engine::AABB makeCenteredBox(const Engine::AABB& box, float ratioX, float ratioY) {
    float padX = box.w * ratioX;
    float padY = box.h * ratioY;
    return Engine::AABB(
        box.x + padX,
        box.y + padY,
        std::max(4.0f, box.w - 2.0f * padX),
        std::max(4.0f, box.h - 2.0f * padY)
    );
}

Engine::AABB makeGroundedHurtBox(const Engine::AABB& box, float trimSideRatio, float trimTopRatio) {
    float padX = box.w * trimSideRatio;
    float padTop = box.h * trimTopRatio;
    return Engine::AABB(
        box.x + padX,
        box.y + padTop,
        std::max(4.0f, box.w - 2.0f * padX),
        std::max(4.0f, box.h - padTop)
    );
}
}

Game::Game() = default;

Game::~Game() {
    shutdown();
}

bool Game::init() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "[Game] Error SDL_Init: " << SDL_GetError() << std::endl;
        return false;
    }

    int imgFlags = IMG_INIT_PNG;
    if ((IMG_Init(imgFlags) & imgFlags) != imgFlags) {
        std::cerr << "[Game] Error IMG_Init: " << IMG_GetError() << std::endl;
        return false;
    }

    if (TTF_Init() != 0) {
        std::cerr << "[Game] Error TTF_Init: " << TTF_GetError() << std::endl;
        return false;
    }

    m_window = SDL_CreateWindow(
        "Sapo Boxeador: Escape del Vacio Dimensional",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        LOGICAL_WIDTH,
        LOGICAL_HEIGHT,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    if (!m_window) {
        std::cerr << "[Game] Error creando ventana: " << SDL_GetError() << std::endl;
        return false;
    }

    m_renderer = SDL_CreateRenderer(m_window, -1, SDL_RENDERER_ACCELERATED);
    if (!m_renderer) {
        std::cerr << "[Game] Error creando renderer: " << SDL_GetError() << std::endl;
        return false;
    }

    SDL_RenderSetLogicalSize(m_renderer, LOGICAL_WIDTH, LOGICAL_HEIGHT);
    SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);

    m_resources = std::make_unique<Engine::ResourceManager>(m_renderer);

    if (!m_resources->loadTexture("bg", "assets/fondo_juego.png") ||
        !m_resources->loadTexture("sapo_move", "assets/sapito_caminata_guardia_muerte__sprite_sheet.png") ||
        !m_resources->loadTexture("sapo_jump", "assets/sapito_salto_aterrizaje_sprite_sheet.png") ||
        !m_resources->loadTexture("scenario", "assets/texturas_escenario.png") ||
        !m_resources->loadTexture("ring", "assets/ring_boxeo_texturas.png") ||
        !m_resources->loadTexture("items", "assets/puerta_y_coleccionables.png") ||
        !m_resources->loadTexture("roach", "assets/villano_debil_cucaracha_sprite_sheet.png") ||
        !m_resources->loadTexture("gargoyle", "assets/villano_estatico_gargola_sprite_sheet.png") ||
        !m_resources->loadTexture("wolf", "assets/villano_final_sprite_sheet.png") ||
        !m_resources->loadTexture("hud", "assets/corazones.png")) {
        return false;
    }

    if (!m_resources->loadFont("title_lg", "assets/PressStart2P-Regular.ttf", 30) ||
        !m_resources->loadFont("title_md", "assets/PressStart2P-Regular.ttf", 18) ||
        !m_resources->loadFont("hud_md", "assets/Silkscreen-Bold.ttf", 16) ||
        !m_resources->loadFont("hud_sm", "assets/Silkscreen-Regular.ttf", 13)) {
        return false;
    }

    m_camera = std::make_unique<Engine::Camera2D>(
        static_cast<float>(LOGICAL_WIDTH),
        static_cast<float>(LOGICAL_HEIGHT),
        WORLD_WIDTH,
        WORLD_HEIGHT
    );
    m_tileMap = std::make_unique<TileMap>(64.0f);
    m_sapo = std::make_unique<Sapo>(Engine::Vector2D(128.0f, 576.0f));
    m_sapo->setTextures(
        m_resources->getTexture("sapo_move"),
        m_resources->getTexture("sapo_jump"),
        m_resources->getTexture("items")
    );

    resetLevel();
    m_state = GameState::MainMenu;
    m_running = true;
    return true;
}

void Game::resetLevel() {
    m_projectiles.clear();
    m_candiesCollected = 0;
    m_inRing = false;
    m_ringSurvivalTimer = RING_SURVIVAL_GOAL;
    m_ringRoachSpawnTimer = 0.0f;
    m_ringRoachSpawnCount = 0;
    m_victoryOutroTimer = 0.0f;
    m_bannerTimer = 0.0f;
    m_statusBanner.clear();
    m_modalKind = InfoModalKind::None;

    m_tileMap->loadFromFile(
        "assets/mapa.txt",
        m_resources->getTexture("scenario"),
        m_resources->getTexture("ring"),
        m_resources->getTexture("items"),
        m_resources->getTexture("roach"),
        m_resources->getTexture("gargoyle"),
        m_resources->getTexture("wolf"),
        m_spawns
    );

    m_sapo->resetState(m_spawns.sapoSpawn);
    m_camera->followCavern(m_sapo->getAABB().center(), CAVERN_WIDTH);
}

void Game::enterRingArena() {
    m_inRing = true;
    m_projectiles.clear();
    m_spawns.cucarachas.clear();
    m_ringSurvivalTimer = RING_SURVIVAL_GOAL;
    m_ringRoachSpawnTimer = 0.0f;
    m_ringRoachSpawnCount = 0;
    m_bannerTimer = 0.0f;
    m_statusBanner.clear();
    m_sapo->setTopDownMode(true);

    Engine::Vector2D ringSpawn(1684.0f, 260.0f);
    m_sapo->setPosition(ringSpawn);
    m_sapo->savePreviousState();

    if (m_spawns.loboSegador) {
        m_spawns.loboSegador->resetBoss(Engine::Vector2D(1856.0f, 250.0f));
        m_spawns.loboSegador->setArenaBounds(SQUARE_RING_MIN_X + 2.0f,
                                             SQUARE_RING_MIN_Y + 2.0f,
                                             SQUARE_RING_MAX_X - 2.0f,
                                             SQUARE_RING_MAX_Y - 2.0f);
        m_spawns.loboSegador->savePreviousState();
    }

    m_camera->lockToRing(RING_ORIGIN_X, 0.0f, 0.0f);

    m_modalKind = InfoModalKind::BossIntro;
    m_state = GameState::InfoModal;
}

void Game::spawnRingCockroach() {
    bool topCorner = (m_ringRoachSpawnCount % 2 == 0);
    float spawnX = topCorner ? 1892.0f : 1660.0f;
    float spawnY = topCorner ? 144.0f : 380.0f;
    Engine::Vector2D vel2D = topCorner ? Engine::Vector2D(-52.0f, 42.0f)
                                       : Engine::Vector2D(52.0f, -42.0f);
    m_ringRoachSpawnCount++;

    auto roach = std::make_unique<Cucaracha>(Engine::Vector2D(spawnX, spawnY), 100.0f);
    roach->setTexture(m_resources->getTexture("roach"));
    roach->setArenaMode(SQUARE_RING_MIN_X + 2.0f,
                        SQUARE_RING_MIN_Y + 2.0f,
                        SQUARE_RING_MAX_X - 2.0f,
                        SQUARE_RING_MAX_Y - 2.0f,
                        vel2D);
    m_spawns.cucarachas.push_back(std::move(roach));

    m_statusBanner = "¡UNA CUCARACHA ENTRO AL RING!";
    m_bannerTimer = 2.0f;
}

void Game::run() {
    Uint64 previousTime = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());
    float lag = 0.0f;

    while (m_running) {
        Uint64 currentTime = SDL_GetPerformanceCounter();
        float deltaTimeMs = static_cast<float>(((currentTime - previousTime) * 1000.0) / freq);
        previousTime = currentTime;

        if (deltaTimeMs > 100.0f) {
            deltaTimeMs = 100.0f;
        }
        if (deltaTimeMs > 0.1f) {
            m_measuredFps = 1000.0f / deltaTimeMs;
        }

        processEvents();

        if (m_state == GameState::Playing || m_state == GameState::Dying || m_state == GameState::VictoryOutro) {
            lag += deltaTimeMs;
            while (lag >= MS_PER_UPDATE) {
                updateFixed(FIXED_DT);
                lag -= MS_PER_UPDATE;
            }
        } else {
            lag = 0.0f;
        }

        float alpha = (m_state == GameState::Playing) ? (lag / MS_PER_UPDATE) : 1.0f;
        render(alpha);

        if (m_fpsDelayMs > 0) {
            SDL_Delay(static_cast<Uint32>(m_fpsDelayMs));
        }
    }
}

void Game::processEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            m_running = false;
            return;
        }

        if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
            SDL_Keycode sym = event.key.keysym.sym;
            bool confirmKey = (sym == SDLK_f || sym == SDLK_RETURN || sym == SDLK_KP_ENTER);

            if (sym == SDLK_1) {
                m_fpsDelayMs = 0;
                std::cout << "[FPS Test] Modo 1: Sin retardo (60 FPS)" << std::endl;
            } else if (sym == SDLK_2) {
                m_fpsDelayMs = 33;
                std::cout << "[FPS Test] Modo 2: SDL_Delay(33ms) (~30 FPS)" << std::endl;
            } else if (sym == SDLK_3) {
                m_fpsDelayMs = 66;
                std::cout << "[FPS Test] Modo 3: SDL_Delay(66ms) (~15 FPS)" << std::endl;
            }

            if (m_state == GameState::MainMenu) {
                if (sym == SDLK_w || sym == SDLK_UP || sym == SDLK_s || sym == SDLK_DOWN) {
                    m_menuSelection = (m_menuSelection == 0) ? 1 : 0;
                } else if (confirmKey) {
                    if (m_menuSelection == 0) {
                        resetLevel();
                        m_state = GameState::Playing;
                    } else {
                        m_running = false;
                    }
                }
            } else if (m_state == GameState::InfoModal) {
                if (confirmKey) {
                    m_modalKind = InfoModalKind::None;
                    m_state = GameState::Playing;
                }
            } else if (m_state == GameState::Playing) {
                if (sym == SDLK_ESCAPE || sym == SDLK_p) {
                    m_state = GameState::Paused;
                    m_menuSelection = 0;
                } else if (sym == SDLK_q) {
                    m_qPressed = true;
                } else if (sym == SDLK_e) {
                    m_ePressed = true;
                }
            } else if (m_state == GameState::Paused) {
                if (sym == SDLK_ESCAPE || sym == SDLK_p) {
                    m_state = GameState::Playing;
                } else if (sym == SDLK_w || sym == SDLK_UP) {
                    m_menuSelection = (m_menuSelection + 2) % 3;
                } else if (sym == SDLK_s || sym == SDLK_DOWN) {
                    m_menuSelection = (m_menuSelection + 1) % 3;
                } else if (confirmKey) {
                    if (m_menuSelection == 0) {
                        m_state = GameState::Playing;
                    } else if (m_menuSelection == 1) {
                        resetLevel();
                        m_state = GameState::Playing;
                    } else {
                        m_state = GameState::MainMenu;
                        m_menuSelection = 0;
                    }
                }
            } else if (m_state == GameState::Victory || m_state == GameState::GameOver) {
                if (confirmKey || sym == SDLK_r) {
                    resetLevel();
                    m_state = GameState::Playing;
                } else if (sym == SDLK_ESCAPE) {
                    m_state = GameState::MainMenu;
                    m_menuSelection = 0;
                }
            }
        }
    }
}

void Game::updateFixed(float dt) {
    if (m_state == GameState::Dying) {
        m_sapo->savePreviousState();
        m_sapo->updateDeathAnimation(dt);
        if (m_sapo->isDeathAnimationFinished()) {
            m_state = GameState::GameOver;
        }
        return;
    }

    if (m_state == GameState::VictoryOutro) {
        m_sapo->savePreviousState();
        if (m_spawns.loboSegador) {
            m_spawns.loboSegador->savePreviousState();
            m_spawns.loboSegador->updateVictoryRage(dt);
        }
        for (auto& roach : m_spawns.cucarachas) {
            roach->savePreviousState();
            roach->update(dt);
        }
        m_victoryOutroTimer -= dt;
        if (m_victoryOutroTimer <= 0.0f) {
            m_state = GameState::Victory;
        }
        return;
    }

    if (m_bannerTimer > 0.0f) {
        m_bannerTimer = std::max(0.0f, m_bannerTimer - dt);
    }

    m_sapo->savePreviousState();
    for (auto& roach : m_spawns.cucarachas) {
        roach->savePreviousState();
    }
    if (m_spawns.loboSegador) {
        m_spawns.loboSegador->savePreviousState();
    }
    for (auto& proj : m_projectiles) {
        proj->savePreviousState();
    }
    for (auto& item : m_spawns.coleccionables) {
        item->savePreviousState();
    }

    if (m_sapo->hasSpinach() && !m_inRing && (m_qPressed || m_ePressed)) {
        ScaleState current = m_sapo->getScaleState();
        ScaleState target = current;
        if (m_qPressed) {
            target = (current == ScaleState::Small) ? ScaleState::Normal : ScaleState::Small;
        } else if (m_ePressed) {
            target = (current == ScaleState::Giant) ? ScaleState::Normal : ScaleState::Giant;
        }

        Engine::AABB testBox;
        m_sapo->canSafelySetScale(target, testBox);
        bool ignoreMagma = (target == ScaleState::Giant);
        if (!m_tileMap->overlapsSolidTile(testBox, ignoreMagma)) {
            m_sapo->commitScaleState(target);
        } else {
            m_statusBanner = "SIN ESPACIO PARA CRECER AQUI";
            m_bannerTimer = 1.6f;
        }
    }

    const Uint8* keyState = SDL_GetKeyboardState(nullptr);
    m_sapo->handleInput(keyState, m_qPressed, m_ePressed, dt);
    m_qPressed = false;
    m_ePressed = false;

    m_sapo->update(dt);

    Engine::Vector2D sapoPos = m_sapo->getPosition();
    Engine::Vector2D sapoVel = m_sapo->getVelocity();
    int brokenMagma = 0;

    sapoPos.x += sapoVel.x * dt;
    Engine::AABB boxX(sapoPos.x, sapoPos.y,
                      m_sapo->getBaseSize().x * m_sapo->getScale(),
                      m_sapo->getBaseSize().y * m_sapo->getScale());
    m_tileMap->resolveHorizontalCollisions(boxX, sapoPos, sapoVel, m_sapo->isGiant(), brokenMagma);

    sapoPos.y += sapoVel.y * dt;
    bool grounded = false;
    Engine::AABB boxY(sapoPos.x, sapoPos.y,
                      m_sapo->getBaseSize().x * m_sapo->getScale(),
                      m_sapo->getBaseSize().y * m_sapo->getScale());
    m_tileMap->resolveVerticalCollisions(boxY, sapoPos, sapoVel, grounded, m_sapo->isGiant(), brokenMagma);

    if (brokenMagma > 0) {
        m_sapo->addScore(brokenMagma * 100);
        m_statusBanner = "¡MURO DE MAGMA DESTRUIDO!";
        m_bannerTimer = 2.2f;
    }

    m_sapo->setPosition(sapoPos);
    m_sapo->setVelocity(sapoVel);
    if (!m_inRing) {
        m_sapo->setGrounded(grounded);
    }

    if (!m_inRing && !m_sapo->isGiant()) {
        Engine::AABB sapoBox = m_sapo->getAABB();
        Engine::AABB magmaProbe(sapoBox.x - 48.0f, sapoBox.y + 4.0f,
                                sapoBox.w + 96.0f, std::max(8.0f, sapoBox.h - 8.0f));
        bool nearMagma = m_tileMap->overlapsSolidTile(magmaProbe, false) &&
                         !m_tileMap->overlapsSolidTile(magmaProbe, true);
        if (nearMagma && m_bannerTimer <= 0.1f) {
            if (m_sapo->hasSpinach()) {
                m_statusBanner = "BLOQUE DE MAGMA: PULSA [E] (GIGANTE) PARA ROMPERLO";
            } else {
                m_statusBanner = "BLOQUE DE MAGMA: NECESITAS LA ESPINACA Y MODO GIGANTE [E]";
            }
            m_bannerTimer = 0.25f;
        }
    }

    if (m_tileMap->checkSpikeHazard(m_sapo->getAABB())) {
        if (!m_sapo->isInvulnerable()) {
            m_sapo->takeDamage(1);
            if (!m_inRing) {
                m_sapo->bounceUp(-280.0f);
            }
        }
    }
    if (m_sapo->getPosition().y > WORLD_HEIGHT) {
        m_sapo->triggerInstantDeath();
        m_state = GameState::Dying;
        return;
    }

    Engine::AABB currentSapoBox = m_sapo->getAABB();
    Engine::AABB sapoHurtBox = makeGroundedHurtBox(currentSapoBox, 0.12f, 0.08f);

    for (auto& item : m_spawns.coleccionables) {
        if (!item->isActive()) {
            continue;
        }
        item->update(dt);
        if (currentSapoBox.intersects(item->getAABB())) {
            ColeccionableType type = item->getType();
            if (type == ColeccionableType::Espinaca) {
                item->setActive(false);
                m_sapo->unlockSpinach();
                m_modalKind = InfoModalKind::SpinachTutorial;
                m_state = GameState::InfoModal;
                return;
            } else if (type == ColeccionableType::Cinturon) {
                item->setActive(false);
                m_sapo->equipBelt();
                m_modalKind = InfoModalKind::BeltObtained;
                m_state = GameState::InfoModal;
                return;
            } else if (type == ColeccionableType::Caramelo) {
                item->setActive(false);
                m_candiesCollected++;
                m_sapo->addScore(100);
            } else if (type == ColeccionableType::PuertaRing && !m_inRing) {
                if (m_sapo->hasBelt()) {
                    enterRingArena();
                    return;
                } else {
                    m_statusBanner = "PUERTA SELLADA: OBTEN PRIMERO TU CINTURON DE CAMPEON";
                    m_bannerTimer = 2.8f;
                }
            }
        }
    }

    for (auto& roach : m_spawns.cucarachas) {
        if (!roach->isActive()) {
            continue;
        }
        roach->update(dt);
        if (!roach->isDefeated()) {
            Engine::AABB roachBox = roach->getAABB();
            Engine::AABB roachHurtBox = makeGroundedHurtBox(roachBox, 0.14f, 0.22f);
            if (m_sapo->isGiant() && currentSapoBox.intersects(roachBox)) {
                roach->takeDamage(1);
                m_sapo->addScore(150);
            } else if (!m_inRing) {
                bool stompFromAbove = (m_sapo->getVelocity().y > 0.0f) &&
                                      (currentSapoBox.top() < roachBox.top()) &&
                                      currentSapoBox.intersects(roachBox) &&
                                      (currentSapoBox.bottom() <= roachBox.top() + roachBox.h * 0.40f);
                if (stompFromAbove) {
                    roach->takeDamage(1);
                    m_sapo->bounceUp(-360.0f);
                    m_sapo->addScore(150);
                } else if (sapoHurtBox.intersects(roachHurtBox)) {
                    m_sapo->takeDamage(1);
                }
            } else if (sapoHurtBox.intersects(roachHurtBox)) {
                m_sapo->takeDamage(1);
            }
        }
    }

    if (!m_inRing) {
        Engine::Vector2D gargoyleTarget = currentSapoBox.center();
        if (m_sapo->getScaleState() == ScaleState::Small) {
            gargoyleTarget.y -= 36.0f;
        }
        for (auto& gargoyle : m_spawns.gargolas) {
            if (!gargoyle->isActive()) {
                continue;
            }
            gargoyle->updateAndShoot(dt, gargoyleTarget, m_projectiles);
        }
    }

    if (m_inRing && m_spawns.loboSegador) {
        m_ringSurvivalTimer = std::max(0.0f, m_ringSurvivalTimer - dt);
        m_ringRoachSpawnTimer += dt;
        if (m_ringRoachSpawnTimer >= RING_ROACH_INTERVAL) {
            m_ringRoachSpawnTimer = 0.0f;
            spawnRingCockroach();
        }

        m_spawns.loboSegador->updateBossAI(dt, currentSapoBox.center(), m_projectiles);

        if (!m_spawns.loboSegador->isDefeated() &&
            sapoHurtBox.intersects(makeCenteredBox(m_spawns.loboSegador->getAABB(), 0.18f, 0.18f))) {
            m_sapo->takeDamage(1);
        }

        if (m_ringSurvivalTimer <= 0.0f) {
            m_sapo->addScore(500);
            m_projectiles.clear();
            for (auto& roach : m_spawns.cucarachas) {
                roach->triggerVictoryDeath();
            }
            m_victoryOutroTimer = 1.65f;
            m_statusBanner = "¡PORTAL ABIERTO! LA MUERTE RUGE DE FURIA";
            m_bannerTimer = 1.65f;
            m_state = GameState::VictoryOutro;
            return;
        }
    }

    for (auto& proj : m_projectiles) {
        if (!proj->isActive()) {
            continue;
        }
        proj->update(dt);

        if (proj->isActive() && m_tileMap->checkProjectileCollision(proj->getAABB())) {
            proj->setActive(false);
            continue;
        }

        if (proj->isActive() && sapoHurtBox.intersects(makeCenteredBox(proj->getAABB(), 0.25f, 0.25f))) {
            proj->setActive(false);
            m_sapo->takeDamage(1);
        }
    }

    m_projectiles.erase(
        std::remove_if(m_projectiles.begin(), m_projectiles.end(),
                       [](const std::unique_ptr<Proyectil>& p) { return !p->isActive(); }),
        m_projectiles.end()
    );

    if (m_sapo->getHP() <= 0) {
        m_state = GameState::Dying;
        return;
    }

    if (!m_inRing) {
        m_camera->followCavern(m_sapo->getAABB().center(), CAVERN_WIDTH);
    }
}

void Game::render(float alpha) {
    SDL_SetRenderDrawColor(m_renderer, 14, 12, 20, 255);
    SDL_RenderClear(m_renderer);

    if (m_state == GameState::MainMenu) {
        renderMainMenu();
    } else {
        renderGameplay(alpha);
        renderHUD();

        if (m_state == GameState::InfoModal) {
            renderInfoModalOverlay();
        } else if (m_state == GameState::Paused) {
            renderPauseOverlay();
        } else if (m_state == GameState::Victory) {
            renderEndScreen(true);
        } else if (m_state == GameState::GameOver) {
            renderEndScreen(false);
        }
    }

    SDL_RenderPresent(m_renderer);
}

void Game::renderMainMenu() {
    SDL_Texture* bg = m_resources->getTexture("bg");
    if (bg) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(bg, nullptr, nullptr, &texW, &texH);
        int splitX = static_cast<int>(texW * (CAVERN_WIDTH / WORLD_WIDTH));
        SDL_Rect src{0, 0, splitX, texH};
        SDL_Rect dst{0, 0, LOGICAL_WIDTH, LOGICAL_HEIGHT};
        SDL_RenderCopy(m_renderer, bg, &src, &dst);
    }

    SDL_SetRenderDrawColor(m_renderer, 10, 8, 16, 160);
    SDL_Rect full{0, 0, LOGICAL_WIDTH, LOGICAL_HEIGHT};
    SDL_RenderFillRect(m_renderer, &full);

    SDL_SetRenderDrawColor(m_renderer, 195, 145, 55, 255);
    SDL_Rect border{90, 42, LOGICAL_WIDTH - 180, LOGICAL_HEIGHT - 84};
    SDL_RenderDrawRect(m_renderer, &border);

    TTF_Font* titleLg = m_resources->getFont("title_lg");
    TTF_Font* titleMd = m_resources->getFont("title_md");
    TTF_Font* hudMd = m_resources->getFont("hud_md");
    TTF_Font* hudSm = m_resources->getFont("hud_sm");

    drawText("SAPO BOXEADOR", titleLg, SDL_Color{245, 195, 65, 255}, LOGICAL_WIDTH / 2, 78, true);
    drawText("ESCAPE DEL VACIO DIMENSIONAL", titleMd, SDL_Color{105, 225, 255, 255}, LOGICAL_WIDTH / 2, 124, true);

    SDL_Texture* sapoMove = m_resources->getTexture("sapo_move");
    if (sapoMove) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(sapoMove, nullptr, nullptr, &texW, &texH);
        int cellW = texW / 8;
        int cellH = texH / 3;
        int frame = static_cast<int>((SDL_GetTicks() / 180) % 4);
        SDL_Rect src{frame * cellW, 2 * cellH, cellW, cellH};
        SDL_Rect dst{(LOGICAL_WIDTH / 2) - 52, 162, 104, 104};
        SDL_RenderCopy(m_renderer, sapoMove, &src, &dst);
    }

    SDL_Color activeColor{255, 225, 95, 255};
    SDL_Color normalColor{185, 185, 200, 255};

    std::string opt0 = (m_menuSelection == 0) ? "> INICIAR AVENTURA <" : "INICIAR AVENTURA";
    std::string opt1 = (m_menuSelection == 1) ? "> SALIR <" : "SALIR";

    drawText(opt0, titleMd, (m_menuSelection == 0) ? activeColor : normalColor, LOGICAL_WIDTH / 2, 294, true);
    drawText(opt1, titleMd, (m_menuSelection == 1) ? activeColor : normalColor, LOGICAL_WIDTH / 2, 336, true);

    drawText("CONTROLES: [A/D] o [Flechas Izq/Der] Mover | [W / Flecha Arriba / ESPACIO] Saltar",
             hudSm, SDL_Color{210, 215, 235, 255}, LOGICAL_WIDTH / 2, 396, true);
    drawText("[Q] Encoger | [E] Gigante | [P / ESC] Pausa | [1 / 2 / 3] Probar FPS (60/30/15)",
             hudSm, SDL_Color{180, 210, 235, 255}, LOGICAL_WIDTH / 2, 424, true);
    drawText("Pulsa [F] o [ENTER] para seleccionar",
             hudMd, SDL_Color{120, 240, 175, 255}, LOGICAL_WIDTH / 2, 474, true);
}

void Game::renderGameplay(float alpha) {
    SDL_Texture* bg = m_resources->getTexture("bg");
    if (bg) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(bg, nullptr, nullptr, &texW, &texH);
        int splitX = static_cast<int>(texW * (CAVERN_WIDTH / WORLD_WIDTH));

        if (!m_inRing) {
            SDL_Rect src{0, 0, splitX, texH};
            SDL_Rect dst = m_camera->worldToScreenRect(0.0f, 0.0f, CAVERN_WIDTH, CAVERN_HEIGHT);
            SDL_RenderCopy(m_renderer, bg, &src, &dst);
        } else {
            SDL_Rect src{splitX, 0, texW - splitX, texH};
            SDL_Rect dst = m_camera->worldToScreenRect(RING_ORIGIN_X, 0.0f, RING_WIDTH, RING_HEIGHT);
            SDL_RenderCopy(m_renderer, bg, &src, &dst);
        }
    }

    m_tileMap->render(m_renderer, *m_camera);

    for (const auto& item : m_spawns.coleccionables) {
        item->renderWithCamera(m_renderer, *m_camera, alpha);
    }

    for (const auto& roach : m_spawns.cucarachas) {
        roach->renderWithCamera(m_renderer, *m_camera, alpha);
    }
    for (const auto& gargoyle : m_spawns.gargolas) {
        gargoyle->renderWithCamera(m_renderer, *m_camera, alpha);
    }
    if (m_inRing && m_spawns.loboSegador) {
        m_spawns.loboSegador->renderWithCamera(m_renderer, *m_camera, alpha);
    }

    m_sapo->renderWithCamera(m_renderer, *m_camera, alpha);

    for (const auto& proj : m_projectiles) {
        proj->renderWithCamera(m_renderer, *m_camera, alpha);
    }
}

void Game::renderHUD() {
    SDL_SetRenderDrawColor(m_renderer, 12, 10, 18, 215);
    SDL_Rect topBar{0, 0, LOGICAL_WIDTH, 46};
    SDL_RenderFillRect(m_renderer, &topBar);

    SDL_Texture* hudTex = m_resources->getTexture("hud");
    TTF_Font* hudMd = m_resources->getFont("hud_md");
    TTF_Font* hudSm = m_resources->getFont("hud_sm");

    if (hudTex) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(hudTex, nullptr, nullptr, &texW, &texH);
        int cellW = texW / 3;
        SDL_Rect heartSrc{0, 0, cellW, texH};

        for (int i = 0; i < m_sapo->getHP(); ++i) {
            SDL_Rect heartDst{14 + i * 34, 8, 30, 30};
            SDL_RenderCopy(m_renderer, hudTex, &heartSrc, &heartDst);
        }
    }

    char ptsBuf[32];
    std::snprintf(ptsBuf, sizeof(ptsBuf), "PTS: %04d", m_sapo->getScore());
    drawText(ptsBuf, hudSm, SDL_Color{245, 225, 130, 255}, 126, 15, false);

    char candyBuf[64];
    std::snprintf(candyBuf, sizeof(candyBuf), "CARAMELOS RAROS: %d/%d",
                  m_candiesCollected, m_spawns.totalCandies);
    drawText(candyBuf, hudSm, SDL_Color{185, 225, 255, 255}, 224, 15, false);

    if (m_sapo->hasSpinach()) {
        drawText("[Q:CHICO E:GIGANTE]", hudSm, SDL_Color{110, 245, 165, 255}, 442, 15, false);
    }
    if (m_sapo->hasBelt()) {
        drawText("[TROFEO: VE A LA PUERTA]", hudSm, SDL_Color{255, 210, 80, 255}, 632, 15, false);
    }

    char fpsBuf[48];
    std::snprintf(fpsBuf, sizeof(fpsBuf), "FPS: %.0f [1/2/3]", m_measuredFps);
    drawText(fpsBuf, hudSm, SDL_Color{180, 195, 220, 255}, 860, 15, false);

    if (m_inRing && m_spawns.loboSegador) {
        SDL_SetRenderDrawColor(m_renderer, 14, 16, 28, 225);
        SDL_Rect ringHudBg{(LOGICAL_WIDTH / 2) - 240, 52, 480, 30};
        SDL_RenderFillRect(m_renderer, &ringHudBg);
        SDL_SetRenderDrawColor(m_renderer, 80, 235, 255, 255);
        SDL_RenderDrawRect(m_renderer, &ringHudBg);

        char ringBuf[96];
        std::snprintf(ringBuf, sizeof(ringBuf), "SOBREVIVE A LA MUERTE: %.1fs", m_ringSurvivalTimer);
        drawText(ringBuf, hudMd, SDL_Color{90, 245, 255, 255}, LOGICAL_WIDTH / 2, 57, true);
    }

    if (m_bannerTimer > 0.0f && !m_statusBanner.empty()) {
        SDL_SetRenderDrawColor(m_renderer, 15, 12, 24, 225);
        SDL_Rect bannerBox{80, LOGICAL_HEIGHT - 44, LOGICAL_WIDTH - 160, 34};
        SDL_RenderFillRect(m_renderer, &bannerBox);
        SDL_SetRenderDrawColor(m_renderer, 245, 200, 75, 255);
        SDL_RenderDrawRect(m_renderer, &bannerBox);
        drawText(m_statusBanner, hudSm, SDL_Color{255, 235, 130, 255},
                 LOGICAL_WIDTH / 2, LOGICAL_HEIGHT - 35, true);
    }
}

void Game::renderInfoModalOverlay() {
    SDL_SetRenderDrawColor(m_renderer, 8, 6, 14, 200);
    SDL_Rect full{0, 0, LOGICAL_WIDTH, LOGICAL_HEIGHT};
    SDL_RenderFillRect(m_renderer, &full);

    SDL_SetRenderDrawColor(m_renderer, 28, 22, 44, 250);
    SDL_Rect panel{110, 82, LOGICAL_WIDTH - 220, 410};
    SDL_RenderFillRect(m_renderer, &panel);

    SDL_SetRenderDrawColor(m_renderer, 240, 190, 65, 255);
    SDL_RenderDrawRect(m_renderer, &panel);

    TTF_Font* titleMd = m_resources->getFont("title_md");
    TTF_Font* hudMd = m_resources->getFont("hud_md");
    TTF_Font* hudSm = m_resources->getFont("hud_sm");

    if (m_modalKind == InfoModalKind::SpinachTutorial) {
        drawText("¡PODER DE LA ESPINACA!", titleMd, SDL_Color{110, 245, 145, 255},
                 LOGICAL_WIDTH / 2, 112, true);

        SDL_Texture* itemsTex = m_resources->getTexture("items");
        if (itemsTex) {
            int texW = 0;
            int texH = 0;
            SDL_QueryTexture(itemsTex, nullptr, nullptr, &texW, &texH);
            int cellW = texW / 4;
            SDL_Rect src{2 * cellW, 0, cellW, texH};
            SDL_Rect dst{(LOGICAL_WIDTH / 2) - 40, 152, 80, 80};
            SDL_RenderCopy(m_renderer, itemsTex, &src, &dst);
        }

        drawText("Has desbloqueado el control de escala dimensional:",
                 hudMd, SDL_Color{235, 235, 245, 255}, LOGICAL_WIDTH / 2, 248, true);
        drawText("[Q] PEQUENO: Pasa bajo estalactitas y esquiva balas por arriba",
                 hudSm, SDL_Color{120, 235, 255, 255}, LOGICAL_WIDTH / 2, 286, true);
        drawText("[E] GIGANTE: Camina lento, destruye magma y aplasta cucarachas",
                 hudSm, SDL_Color{255, 180, 95, 255}, LOGICAL_WIDTH / 2, 316, true);
        drawText("(Vuelve a pulsar [Q] o [E] para volver a tu tamano normal)",
                 hudSm, SDL_Color{185, 190, 215, 255}, LOGICAL_WIDTH / 2, 346, true);
    } else if (m_modalKind == InfoModalKind::BeltObtained) {
        drawText("¡CINTURON DE CAMPEON!", titleMd, SDL_Color{255, 215, 70, 255},
                 LOGICAL_WIDTH / 2, 112, true);

        SDL_Texture* itemsTex = m_resources->getTexture("items");
        if (itemsTex) {
            int texW = 0;
            int texH = 0;
            SDL_QueryTexture(itemsTex, nullptr, nullptr, &texW, &texH);
            int cellW = texW / 4;
            SDL_Rect src{1 * cellW, 0, cellW, texH};
            SDL_Rect dst{(LOGICAL_WIDTH / 2) - 42, 152, 84, 84};
            SDL_RenderCopy(m_renderer, itemsTex, &src, &dst);
        }

        drawText("¡El Sapo Campeon ya tiene su trofeo!",
                 hudMd, SDL_Color{120, 245, 175, 255}, LOGICAL_WIDTH / 2, 252, true);
        drawText("Ahora dirígete a la Puerta Dimensional para tu ultima batalla.",
                 hudSm, SDL_Color{235, 235, 245, 255}, LOGICAL_WIDTH / 2, 292, true);
        drawText("Tip: Usa [E] (Modo Gigante) para derribar el muro de magma que la bloquea.",
                 hudSm, SDL_Color{255, 190, 95, 255}, LOGICAL_WIDTH / 2, 326, true);
    } else if (m_modalKind == InfoModalKind::BossIntro) {
        drawText("¡JUICIO FINAL DE LA MUERTE!", titleMd, SDL_Color{255, 195, 70, 255},
                 LOGICAL_WIDTH / 2, 112, true);

        SDL_Texture* wolfTex = m_resources->getTexture("wolf");
        if (wolfTex) {
            int texW = 0;
            int texH = 0;
            SDL_QueryTexture(wolfTex, nullptr, nullptr, &texW, &texH);
            int cellW = texW / 4;
            int cellH = texH / 5;
            SDL_Rect src{0, 4 * cellH, cellW, cellH};
            SDL_Rect dst{(LOGICAL_WIDTH / 2) - 42, 150, 84, 84};
            SDL_RenderCopy(m_renderer, wolfTex, &src, &dst);
        }

        drawText("Has caido en el Vacio Dimensional frente a LA MUERTE.",
                 hudMd, SDL_Color{90, 245, 255, 255}, LOGICAL_WIDTH / 2, 248, true);
        drawText("MISION: Sobrevive 25 segundos para abrir el portal a tu dimension",
                 hudSm, SDL_Color{255, 230, 120, 255}, LOGICAL_WIDTH / 2, 286, true);
        drawText("CONTROLES: [W A S D] o [Flechas] para moverte y esquivar en 8 direcciones",
                 hudSm, SDL_Color{235, 235, 245, 255}, LOGICAL_WIDTH / 2, 316, true);
        drawText("Alerta: Lanza fuego cada 3s y aparecen cucarachas en el ring cada 5s",
                 hudSm, SDL_Color{255, 130, 130, 255}, LOGICAL_WIDTH / 2, 346, true);
    }

    drawText("Pulsa [F] o [ENTER] para continuar",
             hudMd, SDL_Color{120, 245, 170, 255}, LOGICAL_WIDTH / 2, 412, true);
}

void Game::renderPauseOverlay() {
    SDL_SetRenderDrawColor(m_renderer, 8, 6, 14, 190);
    SDL_Rect full{0, 0, LOGICAL_WIDTH, LOGICAL_HEIGHT};
    SDL_RenderFillRect(m_renderer, &full);

    SDL_SetRenderDrawColor(m_renderer, 32, 26, 48, 245);
    SDL_Rect panel{200, 115, LOGICAL_WIDTH - 400, 345};
    SDL_RenderFillRect(m_renderer, &panel);

    SDL_SetRenderDrawColor(m_renderer, 230, 180, 60, 255);
    SDL_RenderDrawRect(m_renderer, &panel);

    TTF_Font* titleMd = m_resources->getFont("title_md");
    TTF_Font* hudMd = m_resources->getFont("hud_md");
    TTF_Font* hudSm = m_resources->getFont("hud_sm");

    drawText("JUEGO EN PAUSA", titleMd, SDL_Color{255, 210, 75, 255}, LOGICAL_WIDTH / 2, 145, true);

    const char* labels[3] = {"CONTINUAR", "REINICIAR NIVEL", "SALIR AL MENU"};
    for (int i = 0; i < 3; ++i) {
        std::string txt = (m_menuSelection == i) ? (std::string("> ") + labels[i] + " <") : labels[i];
        SDL_Color col = (m_menuSelection == i) ? SDL_Color{255, 230, 100, 255}
                                               : SDL_Color{190, 195, 210, 255};
        drawText(txt, hudMd, col, LOGICAL_WIDTH / 2, 205 + i * 40, true);
    }

    drawText("Mover: [WASD / Flechas] | Saltar: [W / Arriba / ESPACIO] | Escala: [Q / E]",
             hudSm, SDL_Color{180, 200, 225, 255}, LOGICAL_WIDTH / 2, 355, true);
    drawText("Pulsa [F] o [ENTER] para elegir  |  [P / ESC] Reanudar",
             hudSm, SDL_Color{130, 235, 175, 255}, LOGICAL_WIDTH / 2, 395, true);
}

void Game::renderEndScreen(bool victory) {
    SDL_SetRenderDrawColor(m_renderer, 8, 6, 14, 200);
    SDL_Rect full{0, 0, LOGICAL_WIDTH, LOGICAL_HEIGHT};
    SDL_RenderFillRect(m_renderer, &full);

    SDL_SetRenderDrawColor(m_renderer, 28, 22, 42, 245);
    SDL_Rect panel{150, 72, LOGICAL_WIDTH - 300, 430};
    SDL_RenderFillRect(m_renderer, &panel);

    SDL_Color borderCol = victory ? SDL_Color{245, 195, 65, 255} : SDL_Color{215, 55, 65, 255};
    SDL_SetRenderDrawColor(m_renderer, borderCol.r, borderCol.g, borderCol.b, 255);
    SDL_RenderDrawRect(m_renderer, &panel);

    TTF_Font* titleLg = m_resources->getFont("title_lg");
    TTF_Font* hudMd = m_resources->getFont("hud_md");
    TTF_Font* hudSm = m_resources->getFont("hud_sm");

    if (victory) {
        drawText("¡VICTORIA!", titleLg, SDL_Color{255, 215, 70, 255}, LOGICAL_WIDTH / 2, 102, true);
        drawText("¡ESCAPASTE DEL VACIO Y VOLVISTE A TU DIMENSION!", hudMd,
                 SDL_Color{130, 240, 175, 255}, LOGICAL_WIDTH / 2, 152, true);

        SDL_Texture* sapoMove = m_resources->getTexture("sapo_move");
        if (sapoMove) {
            int texW = 0;
            int texH = 0;
            SDL_QueryTexture(sapoMove, nullptr, nullptr, &texW, &texH);
            int cellW = texW / 8;
            int cellH = texH / 3;
            int frame = static_cast<int>((SDL_GetTicks() / 180) % 4);
            SDL_Rect src{frame * cellW, 2 * cellH, cellW, cellH};
            SDL_Rect dst{(LOGICAL_WIDTH / 2) - 42, 186, 84, 84};
            SDL_RenderCopy(m_renderer, sapoMove, &src, &dst);
        }
    } else {
        drawText("GAME OVER", titleLg, SDL_Color{230, 65, 75, 255}, LOGICAL_WIDTH / 2, 102, true);
        drawText("LA MUERTE TE ATRAPO EN EL VACIO DIMENSIONAL", hudMd,
                 SDL_Color{215, 190, 200, 255}, LOGICAL_WIDTH / 2, 152, true);

        SDL_Rect deathDst{(LOGICAL_WIDTH / 2) - 44, 186, 88, 88};
        m_sapo->renderKnockedOutPose(m_renderer, deathDst);
    }

    SDL_Texture* hudTex = m_resources->getTexture("hud");
    if (hudTex) {
        int texW = 0;
        int texH = 0;
        SDL_QueryTexture(hudTex, nullptr, nullptr, &texW, &texH);
        int cellW = texW / 3;
        int earnedStars = victory ? std::clamp((m_candiesCollected + 2) / 3, 1, 3)
                                  : std::clamp(m_candiesCollected / 3, 0, 3);

        for (int i = 0; i < 3; ++i) {
            int colIdx = (i < earnedStars) ? 1 : 2;
            SDL_Rect src{colIdx * cellW, 0, cellW, texH};
            SDL_Rect dst{(LOGICAL_WIDTH / 2) - 96 + i * 68, 282, 56, 56};
            SDL_RenderCopy(m_renderer, hudTex, &src, &dst);
        }
    }

    char scoreBuf[96];
    std::snprintf(scoreBuf, sizeof(scoreBuf), "PUNTAJE FINAL: %04d  |  CARAMELOS RAROS: %d/%d",
                  m_sapo->getScore(), m_candiesCollected, m_spawns.totalCandies);
    drawText(scoreBuf, hudMd, SDL_Color{245, 235, 185, 255}, LOGICAL_WIDTH / 2, 356, true);

    drawText("Pulsa [F], [ENTER] o [R] para jugar de nuevo  |  [ESC] Menu Principal",
             hudSm, SDL_Color{130, 240, 180, 255}, LOGICAL_WIDTH / 2, 422, true);
}

void Game::drawText(const std::string& text,
                    TTF_Font* font,
                    SDL_Color color,
                    int x,
                    int y,
                    bool centered,
                    bool shadow) {
    if (!font || text.empty()) {
        return;
    }

    if (shadow) {
        SDL_Surface* shadowSurf = TTF_RenderUTF8_Blended(font, text.c_str(), SDL_Color{0, 0, 0, 220});
        if (shadowSurf) {
            SDL_Texture* shadowTex = SDL_CreateTextureFromSurface(m_renderer, shadowSurf);
            if (shadowTex) {
                SDL_Rect dst{centered ? (x - shadowSurf->w / 2 + 2) : (x + 2),
                             y + 2,
                             shadowSurf->w,
                             shadowSurf->h};
                SDL_RenderCopy(m_renderer, shadowTex, nullptr, &dst);
                SDL_DestroyTexture(shadowTex);
            }
            SDL_FreeSurface(shadowSurf);
        }
    }

    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) {
        return;
    }

    SDL_Texture* tex = SDL_CreateTextureFromSurface(m_renderer, surf);
    if (tex) {
        SDL_Rect dst{centered ? (x - surf->w / 2) : x, y, surf->w, surf->h};
        SDL_RenderCopy(m_renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

void Game::shutdown() {
    m_projectiles.clear();
    m_spawns.cucarachas.clear();
    m_spawns.gargolas.clear();
    m_spawns.loboSegador.reset();
    m_spawns.coleccionables.clear();
    m_sapo.reset();
    m_tileMap.reset();
    m_camera.reset();

    if (m_resources) {
        m_resources->clear();
        m_resources.reset();
    }

    if (m_renderer) {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }

    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

}