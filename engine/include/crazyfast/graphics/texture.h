#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <cstdint>

namespace cf {

struct Texture {
    SDL_Texture* handle = nullptr;
    uint32_t width = 0;
    uint32_t height = 0;
};

Texture load_texture(SDL_Renderer* renderer, const std::string& path);
void destroy_texture(Texture& texture);

} // namespace cf
