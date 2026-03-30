#pragma once

#include <SDL3/SDL.h>

namespace cf {

class Clock {
public:
    Clock() : m_last(SDL_GetPerformanceCounter()), m_freq(SDL_GetPerformanceFrequency()) {}

    float tick() {
        uint64_t now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>(now - m_last) / static_cast<float>(m_freq);
        m_last = now;
        return dt;
    }

    float get_elapsed() const {
        uint64_t now = SDL_GetPerformanceCounter();
        return static_cast<float>(now - m_last) / static_cast<float>(m_freq);
    }

private:
    uint64_t m_last;
    uint64_t m_freq;
};

} // namespace cf
