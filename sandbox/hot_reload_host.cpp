#include <crazyfast/core/engine.h>

#include <SDL3/SDL.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

#ifndef CRAZYFAST_GAME_LIB_NAME
#define CRAZYFAST_GAME_LIB_NAME "libcrazyfast_game.so"
#endif

namespace {

std::string exe_directory() {
#if defined(__linux__)
    std::array<char, 4096> buf{};
    const ssize_t n = readlink("/proc/self/exe", buf.data(), buf.size() - 1);
    if (n <= 0) {
        return ".";
    }
    buf[static_cast<size_t>(n)] = '\0';
    std::string path(buf.data());
    const auto pos = path.find_last_of('/');
    if (pos == std::string::npos) {
        return ".";
    }
    return path.substr(0, pos);
#else
    return ".";
#endif
}

std::string game_library_path() {
    return exe_directory() + "/" CRAZYFAST_GAME_LIB_NAME;
}

bool read_mtime_ns(const char* path, uint64_t& out) {
    struct stat st {};
    if (stat(path, &st) != 0) {
        return false;
    }
#if defined(__APPLE__)
    out = static_cast<uint64_t>(st.st_mtimespec.tv_sec) * 1000000000ull +
          static_cast<uint64_t>(st.st_mtimespec.tv_nsec);
#else
    out = static_cast<uint64_t>(st.st_mtim.tv_sec) * 1000000000ull +
          static_cast<uint64_t>(st.st_mtim.tv_nsec);
#endif
    return true;
}

using CreateFn = cf::Game* (*)();
using DestroyFn = void (*)(cf::Game*);

struct GameModule {
    void* handle = nullptr;
    CreateFn create = nullptr;
    DestroyFn destroy = nullptr;

    void close() {
        create = nullptr;
        destroy = nullptr;
        if (handle) {
            dlclose(handle);
            handle = nullptr;
        }
    }

    bool open(const std::string& path) {
        close();
        handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!handle) {
            SDL_Log("Hot reload: dlopen failed: %s", dlerror());
            return false;
        }
        create = reinterpret_cast<CreateFn>(dlsym(handle, "crazyfast_game_create"));
        destroy = reinterpret_cast<DestroyFn>(dlsym(handle, "crazyfast_game_destroy"));
        if (!create || !destroy) {
            SDL_Log("Hot reload: missing game exports");
            close();
            return false;
        }
        using ApiFn = const char* (*)();
        if (auto api = reinterpret_cast<ApiFn>(dlsym(handle, "crazyfast_game_api_version"))) {
            if (std::strcmp(api(), "1") != 0) {
                SDL_Log("Hot reload: incompatible game API %s", api());
                close();
                return false;
            }
        }
        return true;
    }
};

class HotReloadHostGame : public cf::Game {
public:
    void on_init(cf::Renderer& renderer) override {
        m_renderer = &renderer;
        m_lib_path = game_library_path();
        if (!m_module.open(m_lib_path)) {
            return;
        }
        if (!read_mtime_ns(m_lib_path.c_str(), m_lib_mtime)) {
            m_lib_mtime = 0;
        }
        m_impl = m_module.create();
        if (m_impl) {
            m_impl->on_init(renderer);
        }
    }

    void on_update(float dt) override {
        if (maybe_reload()) {
            return;
        }
        if (m_impl) {
            m_impl->on_update(dt);
        }
    }

    void on_fixed_update(float dt) override {
        if (m_impl) {
            m_impl->on_fixed_update(dt);
        }
    }

    void on_render(cf::Renderer& renderer) override {
        if (m_impl) {
            m_impl->on_render(renderer);
        }
    }

    void on_shutdown() override {
        if (m_impl && m_module.destroy) {
            m_impl->on_shutdown();
            m_module.destroy(m_impl);
            m_impl = nullptr;
        }
        m_module.close();
    }

private:
    bool maybe_reload() {
        if (m_lib_path.empty() || !m_module.handle) {
            return false;
        }
        uint64_t mtime = 0;
        if (!read_mtime_ns(m_lib_path.c_str(), mtime)) {
            return false;
        }
        if (mtime == m_lib_mtime) {
            return false;
        }
        m_lib_mtime = mtime;

        SDL_Log("Hot reload: reloading %s", m_lib_path.c_str());

        if (m_impl && m_module.destroy) {
            m_impl->on_shutdown();
            m_module.destroy(m_impl);
            m_impl = nullptr;
        }
        m_module.close();

        if (!m_module.open(m_lib_path)) {
            return true;
        }
        m_impl = m_module.create();
        if (m_impl && m_renderer) {
            m_impl->on_init(*m_renderer);
        }
        return true;
    }

    cf::Renderer* m_renderer = nullptr;
    std::string m_lib_path;
    uint64_t m_lib_mtime = 0;
    GameModule m_module;
    cf::Game* m_impl = nullptr;
};

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    cf::Engine engine("CrazyFast Runner (hot reload)", 1280, 720);
    HotReloadHostGame host;
    engine.run(host);
    return 0;
}
