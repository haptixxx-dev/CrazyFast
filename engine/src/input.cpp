#include <crazyfast/core/input.h>
#include <cstring>

namespace cf {

bool Input::s_keys[MAX_KEYS] = {};
bool Input::s_prev_keys[MAX_KEYS] = {};
bool Input::s_buttons[MAX_BUTTONS] = {};
bool Input::s_prev_buttons[MAX_BUTTONS] = {};
float Input::s_mouse_x = 0.0f;
float Input::s_mouse_y = 0.0f;
float Input::s_mouse_dx = 0.0f;
float Input::s_mouse_dy = 0.0f;
float Input::s_scroll = 0.0f;

void Input::update() {
    std::memcpy(s_prev_keys, s_keys, sizeof(s_keys));
    std::memcpy(s_prev_buttons, s_buttons, sizeof(s_buttons));
    s_mouse_dx = 0.0f;
    s_mouse_dy = 0.0f;
    s_scroll = 0.0f;
}

void Input::process_event(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
            if (event.key.scancode < MAX_KEYS)
                s_keys[event.key.scancode] = true;
            break;
        case SDL_EVENT_KEY_UP:
            if (event.key.scancode < MAX_KEYS)
                s_keys[event.key.scancode] = false;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event.button.button < MAX_BUTTONS)
                s_buttons[event.button.button] = true;
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.button < MAX_BUTTONS)
                s_buttons[event.button.button] = false;
            break;
        case SDL_EVENT_MOUSE_MOTION:
            s_mouse_x = event.motion.x;
            s_mouse_y = event.motion.y;
            s_mouse_dx += event.motion.xrel;
            s_mouse_dy += event.motion.yrel;
            break;
        case SDL_EVENT_MOUSE_WHEEL:
            s_scroll += event.wheel.y;
            break;
    }
}

bool Input::key_down(SDL_Scancode key) { return s_keys[key]; }
bool Input::key_pressed(SDL_Scancode key) { return s_keys[key] && !s_prev_keys[key]; }
bool Input::key_released(SDL_Scancode key) { return !s_keys[key] && s_prev_keys[key]; }

bool Input::mouse_down(uint8_t button) { return s_buttons[button]; }
bool Input::mouse_pressed(uint8_t button) { return s_buttons[button] && !s_prev_buttons[button]; }
bool Input::mouse_released(uint8_t button) { return !s_buttons[button] && s_prev_buttons[button]; }

glm::vec2 Input::mouse_position() { return {s_mouse_x, s_mouse_y}; }
glm::vec2 Input::mouse_delta() { return {s_mouse_dx, s_mouse_dy}; }
float Input::scroll_delta() { return s_scroll; }

} // namespace cf
