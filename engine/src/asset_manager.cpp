#include <crazyfast/assets/asset_manager.h>

namespace cf {

AssetManager::AssetManager(SDL_Renderer* renderer) : m_renderer(renderer) {}

AssetManager::~AssetManager() {
    unload_all();
}

const Texture& AssetManager::load_texture(const std::string& path) {
    auto it = m_textures.find(path);
    if (it != m_textures.end()) return it->second;

    Texture tex = cf::load_texture(m_renderer, path);
    auto [inserted, _] = m_textures.emplace(path, tex);
    return inserted->second;
}

const Texture* AssetManager::get_texture(const std::string& path) const {
    auto it = m_textures.find(path);
    if (it == m_textures.end()) return nullptr;
    return &it->second;
}

void AssetManager::unload_all() {
    for (auto& [path, tex] : m_textures) {
        destroy_texture(tex);
    }
    m_textures.clear();
}

} // namespace cf
