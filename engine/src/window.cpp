#include <crazyfast/core/window.h>
#include <crazyfast/core/input.h>

namespace cf {

Window::Window(const std::string& title, int width, int height, Uint64 create_flags)
    : m_width(width), m_height(height) {
    m_window = SDL_CreateWindow(title.c_str(), width, height, create_flags);
    if (!m_window) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
    }
}

Window::~Window() {
    if (m_window) {
        SDL_DestroyWindow(m_window);
    }
}

void Window::poll_events(bool& running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        Input::process_event(event);
        switch (event.type) {
            case SDL_EVENT_QUIT:
                running = false;
                break;
            case SDL_EVENT_WINDOW_RESIZED:
                m_width = event.window.data1;
                m_height = event.window.data2;
                break;
        }
    }
}

} // namespace cf
