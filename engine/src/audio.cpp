#include <crazyfast/audio/audio.h>
#include <cstring>

namespace cf {

AudioSystem::AudioSystem() {
    SDL_AudioSpec spec = {};
    spec.freq = 44100;
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;

    m_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (m_stream) {
        SDL_ResumeAudioStreamDevice(m_stream);
    }
}

AudioSystem::~AudioSystem() {
    if (m_stream) {
        SDL_DestroyAudioStream(m_stream);
    }
}

SoundID AudioSystem::load_wav(const std::string& path) {
    SDL_AudioSpec spec;
    uint8_t* buf = nullptr;
    uint32_t len = 0;

    if (!SDL_LoadWAV(path.c_str(), &spec, &buf, &len)) {
        SDL_Log("Failed to load WAV %s: %s", path.c_str(), SDL_GetError());
        return 0;
    }

    SoundID id = m_next_id++;
    Sound& sound = m_sounds[id];
    sound.spec = spec;
    sound.data.assign(buf, buf + len);
    SDL_free(buf);

    return id;
}

void AudioSystem::play(SoundID id, float volume, bool loop) {
    auto it = m_sounds.find(id);
    if (it == m_sounds.end() || !m_stream) return;

    // Simple: just put audio data on the stream
    // For a full engine, you'd mix multiple sources
    SDL_PutAudioStreamData(m_stream, it->second.data.data(),
                           static_cast<int>(it->second.data.size()));
}

void AudioSystem::stop_all() {
    if (m_stream) {
        SDL_ClearAudioStream(m_stream);
    }
}

void AudioSystem::set_master_volume(float volume) {
    m_master_volume = volume;
}

} // namespace cf
