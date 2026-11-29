#ifndef ENGINE_RESOURCE_MANAGER_H
#define ENGINE_RESOURCE_MANAGER_H

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>
#include <unordered_map>

namespace Engine {

class ResourceManager {
public:
    explicit ResourceManager(SDL_Renderer* renderer);
    ~ResourceManager();

    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    SDL_Texture* loadTexture(const std::string& id, const std::string& filePath);
    SDL_Texture* getTexture(const std::string& id) const;

    TTF_Font* loadFont(const std::string& id, const std::string& filePath, int ptSize);
    TTF_Font* getFont(const std::string& id) const;

    void clear();

private:
    SDL_Renderer* m_renderer = nullptr;
    std::unordered_map<std::string, SDL_Texture*> m_textures;
    std::unordered_map<std::string, TTF_Font*> m_fonts;
};

} // namespace Engine

#endif // ENGINE_RESOURCE_MANAGER_H