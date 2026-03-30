#include <crazyfast/graphics/texture.h>
#include <stb_image.h>

namespace cf {

Texture load_texture(SDL_Renderer* renderer, const std::string& path) {
    Texture tex;
    int w, h, channels;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &channels, 4);
    if (!data) {
        SDL_Log("Failed to load texture: %s", path.c_str());
        return tex;
    }

    tex.width = static_cast<uint32_t>(w);
    tex.height = static_cast<uint32_t>(h);

    SDL_Surface* surface = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, data, w * 4);
    if (surface) {
        tex.handle = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_DestroySurface(surface);
    }

    stbi_image_free(data);
    return tex;
}

void destroy_texture(Texture& texture) {
    if (texture.handle) {
        SDL_DestroyTexture(texture.handle);
        texture.handle = nullptr;
    }
}

} // namespace cf
