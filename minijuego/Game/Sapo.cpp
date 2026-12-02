#include "Sapo.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace Game {

namespace {
constexpr float MOVE_SPEED_NORMAL = 250.0f;
constexpr float MOVE_SPEED_SMALL = 235.0f;
constexpr float MOVE_SPEED_GIANT = 145.0f;
constexpr float GRAVITY = 1450.0f;
constexpr float JUMP_IMPULSE = -645.0f;
constexpr float JUMP_IMPULSE_SMALL = -510.0f;
constexpr float BASE_WIDTH = 34.0f;
constexpr float BASE_HEIGHT = 44.0f;
}

Sapo::Sapo(const Engine::Vector2D& spawnPos)
    : Entity(spawnPos, Engine::Vector2D(BASE_WIDTH, BASE_HEIGHT)) {
    updateBeltHierarchy();
}

void Sapo::setTextures(SDL_Texture* moveSheet, SDL_Texture* jumpSheet, SDL_Texture* beltTex) {
    m_moveTexture = moveSheet;
    m_jumpTexture = jumpSheet;
    m_beltTexture = beltTex;

    int texW = 0;
    int texH = 0;
    if (m_moveTexture) {
        SDL_QueryTexture(m_moveTexture, nullptr, nullptr, &texW, &texH);
        m_moveCellW = texW / 8;
        m_moveCellH = texH / 3;
    }
    if (m_jumpTexture) {
        SDL_QueryTexture(m_jumpTexture, nullptr, nullptr, &texW, &texH);
        m_jumpCellW = texW / 3;
        m_jumpCellH = texH / 2;
    }
    if (m_beltTexture) {
        SDL_QueryTexture(m_beltTexture, nullptr, nullptr, &texW, &texH);
        m_beltCellW = texW / 4;
        m_beltCellH = texH;
    }
}

void Sapo::setTopDownMode(bool topDown) {
    m_topDownMode = topDown;
    m_velocity = Engine::Vector2D(0.0f, 0.0f);
    if (m_topDownMode) {
        m_scaleState = ScaleState::Normal;
        setScale(0.76f);
        m_visualScale = 0.76f;
        updateBeltHierarchy();
    }
}

void Sapo::unlockSpinach() {
    m_hasSpinach = true;
    m_score += 150;
}

void Sapo::equipBelt() {
    m_hasBelt = true;
    m_score += 200;
    updateBeltHierarchy();
}

float Sapo::getScaleFactorFor(ScaleState state) const {
    if (state == ScaleState::Small) {
        return 0.44f;
    }
    if (state == ScaleState::Giant) {
        return 1.85f;
    }
    return 1.0f;
}

bool Sapo::canSafelySetScale(ScaleState targetState, Engine::AABB& outTestBox) const {
    float oldBottom = m_position.y + (m_baseSize.y * m_scale);
    float oldCenterX = m_position.x + (m_baseSize.x * m_scale * 0.5f);

    float targetScale = getScaleFactorFor(targetState);
    float newW = m_baseSize.x * targetScale;
    float newH = m_baseSize.y * targetScale;
    outTestBox = Engine::AABB(oldCenterX - (newW * 0.5f), oldBottom - newH, newW, newH);
    return true;
}

void Sapo::commitScaleState(ScaleState newState) {
    Engine::AABB newBox;
    canSafelySetScale(newState, newBox);
    m_scaleState = newState;
    setScale(getScaleFactorFor(newState));
    m_position.x = newBox.x;
    m_position.y = newBox.y;
    updateWorldMatrix();
    updateBeltHierarchy();
}

void Sapo::handleInput(const Uint8* keyState, bool qPressed, bool ePressed, float dt) {
    (void)qPressed;
    (void)ePressed;

    if (m_hp <= 0) {
        m_velocity = Engine::Vector2D(0.0f, 0.0f);
        return;
    }

    Engine::Vector2D inputDir(0.0f, 0.0f);
    if (keyState[SDL_SCANCODE_A] || keyState[SDL_SCANCODE_LEFT]) {
        inputDir.x -= 1.0f;
    }
    if (keyState[SDL_SCANCODE_D] || keyState[SDL_SCANCODE_RIGHT]) {
        inputDir.x += 1.0f;
    }

    if (m_topDownMode) {
        if (keyState[SDL_SCANCODE_W] || keyState[SDL_SCANCODE_UP]) {
            inputDir.y -= 1.0f;
        }
        if (keyState[SDL_SCANCODE_S] || keyState[SDL_SCANCODE_DOWN]) {
            inputDir.y += 1.0f;
        }
    } else {
        bool jumpKey = keyState[SDL_SCANCODE_W] || keyState[SDL_SCANCODE_UP] || keyState[SDL_SCANCODE_SPACE];
        if (jumpKey && m_isGrounded) {
            m_velocity.y = (m_scaleState == ScaleState::Small) ? JUMP_IMPULSE_SMALL : JUMP_IMPULSE;
            m_isGrounded = false;
            m_animRow = 0;
            m_animFrame = 0;
            m_animTimer = 0.0f;
        }
    }

    Engine::Vector2D normDir = inputDir.normalized();
    float activeSpeed = MOVE_SPEED_NORMAL;
    if (m_scaleState == ScaleState::Giant) {
        activeSpeed = MOVE_SPEED_GIANT;
    } else if (m_scaleState == ScaleState::Small) {
        activeSpeed = MOVE_SPEED_SMALL;
    }
    if (m_topDownMode) {
        activeSpeed = 205.0f;
    }

    if (m_topDownMode) {
        m_velocity = normDir * activeSpeed;
    } else {
        m_velocity.x = normDir.x * activeSpeed;
    }

    if (normDir.lengthSquared() > 0.0f) {
        m_dotTelemetryTimer += dt;
        if (m_dotTelemetryTimer >= 0.45f) {
            Engine::Vector2D refUp(0.0f, -1.0f);
            float dotVal = normDir.dot(refUp);
            std::cout << "[Vector2D] Dir: (" << normDir.x << ", " << normDir.y
                      << ") | Vel: " << (normDir * activeSpeed).length()
                      << " px/s | Producto Punto (ref arriba): " << dotVal << std::endl;
            m_dotTelemetryTimer = 0.0f;
        }
    }
}

void Sapo::update(float dt) {
    if (m_invulnerableTimer > 0.0f) {
        m_invulnerableTimer = std::max(0.0f, m_invulnerableTimer - dt);
    }

    float scaleDiff = m_scale - m_visualScale;
    if (std::abs(scaleDiff) > 0.002f) {
        m_visualScale += scaleDiff * std::min(1.0f, dt * 11.0f);
    } else {
        m_visualScale = m_scale;
    }

    if (m_hp <= 0) {
        updateDeathAnimation(dt);
        return;
    }

    if (!m_topDownMode) {
        m_velocity.y += GRAVITY * dt;
    }

    updateWorldMatrix();
    updateBeltHierarchy();

    if (!m_topDownMode && !m_isGrounded) {
        m_useJumpSheet = true;
        if (m_velocity.x < -1.0f) {
            m_facingLeft = true;
        } else if (m_velocity.x > 1.0f) {
            m_facingLeft = false;
        }
        int targetRow = (m_velocity.y < 0.0f) ? 0 : 1;
        if (m_animRow != targetRow) {
            m_animRow = targetRow;
            m_animFrame = 0;
            m_animTimer = 0.0f;
        }
        m_animColOffset = 0;
        if (m_animFrame == 0) {
            m_animTimer += dt;
            if (m_animTimer >= 0.12f) {
                m_animFrame = 1;
                m_animTimer = 0.0f;
            }
        }
        return;
    }

    m_useJumpSheet = false;
    bool isMoving = (std::abs(m_velocity.x) > 5.0f) || (m_topDownMode && std::abs(m_velocity.y) > 5.0f);

    if (isMoving) {
        float frameStep = (m_scaleState == ScaleState::Giant) ? 0.15f : 0.10f;
        m_animTimer += dt;
        if (m_animTimer >= frameStep) {
            m_animFrame = (m_animFrame + 1) % 4;
            m_animTimer = 0.0f;
        }

        if (m_topDownMode && std::abs(m_velocity.y) > std::abs(m_velocity.x)) {
            m_animRow = 1;
            m_animColOffset = (m_velocity.y > 0.0f) ? 0 : 4;
        } else {
            m_animRow = 0;
            if (m_velocity.x >= 0.0f) {
                m_facingLeft = false;
                m_animColOffset = 0;
            } else {
                m_facingLeft = true;
                m_animColOffset = 4;
            }
        }
    } else {
        m_animRow = 2;
        m_animColOffset = 0;
        m_animTimer += dt;
        if (m_animTimer >= 0.18f) {
            m_animFrame = (m_animFrame + 1) % 4;
            m_animTimer = 0.0f;
        }
    }
}

void Sapo::updateDeathAnimation(float dt) {
    m_useJumpSheet = false;
    m_animRow = 2;
    m_animColOffset = 4;

    if (m_deathFinished) {
        m_animFrame = 3;
        return;
    }

    m_deathTimer += dt;
    if (m_deathTimer >= 0.40f) {
        m_deathTimer = 0.0f;
        if (m_deathStep < 3) {
            m_deathStep++;
        } else {
            m_deathFinished = true;
        }
    }
    m_animFrame = m_deathStep;
}

void Sapo::updateBeltHierarchy() {
    Engine::Matrix3x3 localBelt =
        Engine::Matrix3x3::translation(m_baseSize.x * 0.15f, m_baseSize.y * 0.54f) *
        Engine::Matrix3x3::scaling(0.70f);

    m_beltWorldMatrix = m_worldMatrix * localBelt;
}

void Sapo::takeDamage(int amount) {
    if (m_invulnerableTimer > 0.0f || m_hp <= 0) {
        return;
    }
    m_hp = std::max(0, m_hp - amount);
    if (m_hp == 0) {
        m_deathTimer = 0.0f;
        m_deathStep = 0;
        m_deathFinished = false;
        m_invulnerableTimer = 0.0f;
    } else {
        m_invulnerableTimer = 1.40f;
    }
}

void Sapo::triggerInstantDeath() {
    if (m_hp <= 0) {
        return;
    }
    m_hp = 0;
    m_invulnerableTimer = 0.0f;
    m_deathTimer = 0.0f;
    m_deathStep = 0;
    m_deathFinished = false;
}

void Sapo::bounceUp(float impulse) {
    m_velocity.y = impulse;
    m_isGrounded = false;
}

void Sapo::resetState(const Engine::Vector2D& spawnPos) {
    m_hp = m_maxHp;
    m_score = 0;
    m_isGrounded = false;
    m_topDownMode = false;
    m_hasSpinach = false;
    m_hasBelt = false;
    m_facingLeft = false;
    m_invulnerableTimer = 0.0f;
    m_animTimer = 0.0f;
    m_animFrame = 0;
    m_animRow = 2;
    m_animColOffset = 0;
    m_deathTimer = 0.0f;
    m_deathStep = 0;
    m_deathFinished = false;
    m_velocity = Engine::Vector2D(0.0f, 0.0f);
    m_scaleState = ScaleState::Normal;
    setScale(1.0f);
    m_visualScale = 1.0f;
    m_position = spawnPos;
    m_prevPosition = spawnPos;
    updateWorldMatrix();
    updateBeltHierarchy();
}

void Sapo::render(SDL_Renderer* renderer, const SDL_Rect& screenRect) {
    Uint8 alphaMod = (m_invulnerableTimer > 0.0f && m_hp > 0) ? 115 : 255;

    if (m_useJumpSheet && m_jumpTexture) {
        int drawW = static_cast<int>(screenRect.w * 1.62f);
        int drawH = static_cast<int>(screenRect.h * 1.14f);
        SDL_Rect jumpVisualRect{
            screenRect.x + (screenRect.w - drawW) / 2,
            screenRect.y,
            drawW,
            drawH
        };
        SDL_SetTextureAlphaMod(m_jumpTexture, alphaMod);
        int col = (m_animFrame == 0) ? 0 : 1;
        SDL_Rect src{col * m_jumpCellW, m_animRow * m_jumpCellH, m_jumpCellW, m_jumpCellH};
        SDL_RendererFlip flip = m_facingLeft ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        SDL_RenderCopyEx(renderer, m_jumpTexture, &src, &jumpVisualRect, 0.0, nullptr, flip);
        SDL_SetTextureAlphaMod(m_jumpTexture, 255);
    } else if (m_moveTexture) {
        SDL_Rect visualRect{
            screenRect.x - static_cast<int>(screenRect.w * 0.22f),
            screenRect.y - static_cast<int>(screenRect.h * 0.12f),
            static_cast<int>(screenRect.w * 1.44f),
            static_cast<int>(screenRect.h * 1.16f)
        };
        SDL_SetTextureAlphaMod(m_moveTexture, alphaMod);
        int col = m_animColOffset + (m_animFrame % 4);
        SDL_Rect src{col * m_moveCellW, m_animRow * m_moveCellH, m_moveCellW, m_moveCellH};
        SDL_RenderCopy(renderer, m_moveTexture, &src, &visualRect);
        SDL_SetTextureAlphaMod(m_moveTexture, 255);
    }
}

void Sapo::renderKnockedOutPose(SDL_Renderer* renderer, const SDL_Rect& dstRect) {
    if (!m_moveTexture) {
        return;
    }
    SDL_SetTextureAlphaMod(m_moveTexture, 255);
    SDL_Rect src{7 * m_moveCellW, 2 * m_moveCellH, m_moveCellW, m_moveCellH};
    SDL_RenderCopy(renderer, m_moveTexture, &src, &dstRect);
}

void Sapo::renderWithCamera(SDL_Renderer* renderer, const Engine::Camera2D& camera, float alpha) {
    Engine::Vector2D interpPos = getInterpolatedPosition(alpha);
    float logicalW = m_baseSize.x * m_scale;
    float logicalH = m_baseSize.y * m_scale;

    float visW = m_baseSize.x * m_visualScale;
    float visH = m_baseSize.y * m_visualScale;
    float anchorX = interpPos.x + (logicalW - visW) * 0.5f;
    float anchorY = interpPos.y + (logicalH - visH);

    SDL_Rect screenRect = camera.worldToScreenRect(anchorX, anchorY, visW, visH);
    render(renderer, screenRect);

    if (m_hasBelt && m_beltTexture && m_hp > 0) {
        Uint8 alphaMod = (m_invulnerableTimer > 0.0f) ? 115 : 255;
        SDL_SetTextureAlphaMod(m_beltTexture, alphaMod);

        float ratio = (m_scale > 0.001f) ? (m_visualScale / m_scale) : 1.0f;
        Engine::Vector2D deltaInterp = interpPos - m_position;
        Engine::Vector2D beltPos = m_beltWorldMatrix.getTranslation() + deltaInterp;
        Engine::Vector2D beltScale = m_beltWorldMatrix.getScale();
        float beltW = m_baseSize.x * beltScale.x * 1.15f * ratio;
        float beltH = m_baseSize.y * beltScale.y * 0.55f * ratio;

        float beltX = anchorX + (beltPos.x - interpPos.x) * ratio - 1.0f;
        float beltY = anchorY + (beltPos.y - interpPos.y) * ratio;

        SDL_Rect beltSrc{1 * m_beltCellW, 0, m_beltCellW, m_beltCellH};
        SDL_Rect beltDst = camera.worldToScreenRect(beltX, beltY, beltW, beltH);
        SDL_RenderCopy(renderer, m_beltTexture, &beltSrc, &beltDst);

        SDL_SetTextureAlphaMod(m_beltTexture, 255);
    }
}

}