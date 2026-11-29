#include "Villano.h"
#include <algorithm>

namespace Game {

Villano::Villano(const Engine::Vector2D& pos, const Engine::Vector2D& size, int hp)
    : Entity(pos, size),
      m_hp(hp) {}

void Villano::takeDamage(int amount) {
    if (m_defeated) {
        return;
    }
    m_hp = std::max(0, m_hp - amount);
    if (m_hp == 0) {
        m_defeated = true;
    }
}

} // namespace Game