#include <crazyfast/scene/scene.h>

namespace cf {

void SceneManager::register_scene(const std::string& name, std::unique_ptr<Scene> scene) {
    m_scenes[name] = std::move(scene);
}

void SceneManager::switch_to(const std::string& name) {
    m_pending_switch = name;
}

void SceneManager::update(float dt) {
    if (!m_pending_switch.empty()) {
        if (m_active) {
            m_active->on_exit(m_registry);
            m_registry.clear();
        }
        auto it = m_scenes.find(m_pending_switch);
        if (it != m_scenes.end()) {
            m_active = it->second.get();
            m_active->on_enter(m_registry);
        }
        m_pending_switch.clear();
    }

    if (m_active) {
        m_active->on_update(m_registry, dt);
    }
}

void SceneManager::fixed_update(float dt) {
    if (m_active) {
        m_active->on_fixed_update(m_registry, dt);
    }
}

void SceneManager::render() {
    if (m_active) {
        m_active->on_render(m_registry);
    }
}

} // namespace cf
