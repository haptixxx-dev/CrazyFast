#pragma once

#include <SDL3/SDL.h>
#include <glm/vec2.hpp>

namespace cf {

class Input {
public:
    static void update();

    static bool key_down(SDL_Scancode key);
    static bool key_pressed(SDL_Scancode key);
    static bool key_released(SDL_Scancode key);

    static bool mouse_down(uint8_t button);
    static bool mouse_pressed(uint8_t button);
    static bool mouse_released(uint8_t button);
    static glm::vec2 mouse_position();
    static glm::vec2 mouse_delta();
    static float scroll_delta();

    static void process_event(const SDL_Event& event);

private:
    static constexpr int MAX_KEYS = 512;
    static constexpr int MAX_BUTTONS = 8;

    static bool s_keys[MAX_KEYS];
    static bool s_prev_keys[MAX_KEYS];
    static bool s_buttons[MAX_BUTTONS];
    static bool s_prev_buttons[MAX_BUTTONS];
    static float s_mouse_x, s_mouse_y;
    static float s_mouse_dx, s_mouse_dy;
    static float s_scroll;
};

} // namespace cf
