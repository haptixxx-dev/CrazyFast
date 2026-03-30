#pragma once

#include <crazyfast/graphics/texture.h>
#include <string>
#include <unordered_map>

namespace cf {

class AssetManager {
public:
    explicit AssetManager(SDL_Renderer* renderer);
    ~AssetManager();

    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    const Texture& load_texture(const std::string& path);
    const Texture* get_texture(const std::string& path) const;
    void unload_all();

private:
    SDL_Renderer* m_renderer;
    std::unordered_map<std::string, Texture> m_textures;
};

} // namespace cf
