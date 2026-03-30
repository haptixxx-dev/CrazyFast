#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>

namespace cf {

using SoundID = uint32_t;

class AudioSystem {
public:
    AudioSystem();
    ~AudioSystem();

    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    SoundID load_wav(const std::string& path);
    void play(SoundID id, float volume = 1.0f, bool loop = false);
    void stop_all();

    void set_master_volume(float volume);

private:
    struct Sound {
        std::vector<uint8_t> data;
        SDL_AudioSpec spec;
    };

    SDL_AudioStream* m_stream = nullptr;
    std::unordered_map<SoundID, Sound> m_sounds;
    SoundID m_next_id = 1;
    float m_master_volume = 1.0f;
};

} // namespace cf
