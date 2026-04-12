#pragma once

#include <string>
#include <SDL3/SDL.h>

namespace cf {

class Window {
public:
    Window(const std::string& title, int width, int height,
           Uint64 create_flags = SDL_WINDOW_RESIZABLE);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool is_valid() const { return m_window != nullptr; }
    SDL_Window* get_handle() const { return m_window; }
    int get_width() const { return m_width; }
    int get_height() const { return m_height; }

    void poll_events(bool& running);

private:
    SDL_Window* m_window = nullptr;
    int m_width;
    int m_height;
};

} // namespace cf
