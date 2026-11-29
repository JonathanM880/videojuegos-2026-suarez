#include "ResourceManager.h"
#include <SDL_image.h>
#include <iostream>

namespace Engine {

ResourceManager::ResourceManager(SDL_Renderer* renderer)
    : m_renderer(renderer) {}

ResourceManager::~ResourceManager() {
    clear();
}

SDL_Texture* ResourceManager::loadTexture(const std::string& id, const std::string& filePath) {
    auto it = m_textures.find(id);
    if (it != m_textures.end()) {
        return it->second;
    }

    SDL_Texture* texture = IMG_LoadTexture(m_renderer, filePath.c_str());
    if (!texture) {
        std::cerr << "[ResourceManager] Error cargando textura '" << filePath
                  << "': " << IMG_GetError() << std::endl;
        return nullptr;
    }

    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    m_textures[id] = texture;
    return texture;
}

SDL_Texture* ResourceManager::getTexture(const std::string& id) const {
    auto it = m_textures.find(id);
    if (it != m_textures.end()) {
        return it->second;
    }
    return nullptr;
}

TTF_Font* ResourceManager::loadFont(const std::string& id, const std::string& filePath, int ptSize) {
    auto it = m_fonts.find(id);
    if (it != m_fonts.end()) {
        return it->second;
    }

    TTF_Font* font = TTF_OpenFont(filePath.c_str(), ptSize);
    if (!font) {
        std::cerr << "[ResourceManager] Error cargando fuente '" << filePath
                  << "': " << TTF_GetError() << std::endl;
        return nullptr;
    }

    m_fonts[id] = font;
    return font;
}

TTF_Font* ResourceManager::getFont(const std::string& id) const {
    auto it = m_fonts.find(id);
    if (it != m_fonts.end()) {
        return it->second;
    }
    return nullptr;
}

void ResourceManager::clear() {
    for (auto& pair : m_textures) {
        if (pair.second) {
            SDL_DestroyTexture(pair.second);
        }
    }
    m_textures.clear();

    for (auto& pair : m_fonts) {
        if (pair.second) {
            TTF_CloseFont(pair.second);
        }
    }
    m_fonts.clear();
}

} // namespace Engine