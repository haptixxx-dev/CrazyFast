#pragma once

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <SDL3/SDL.h>

namespace cf {

struct Sprite {
    SDL_Texture* texture = nullptr;
    glm::vec4 uv_rect = {0.0f, 0.0f, 1.0f, 1.0f};
    glm::vec2 origin = {0.5f, 0.5f};
    glm::vec4 tint = {1.0f, 1.0f, 1.0f, 1.0f};
    int layer = 0;
};

} // namespace cf
