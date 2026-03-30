#pragma once

#include <crazyfast/ecs/ecs.h>
#include <string>
#include <memory>
#include <unordered_map>

namespace cf {

class Scene {
public:
    virtual ~Scene() = default;

    virtual void on_enter(Registry& registry) {}
    virtual void on_update(Registry& registry, float dt) {}
    virtual void on_fixed_update(Registry& registry, float dt) {}
    virtual void on_render(Registry& registry) {}
    virtual void on_exit(Registry& registry) {}
};

class SceneManager {
public:
    void register_scene(const std::string& name, std::unique_ptr<Scene> scene);
    void switch_to(const std::string& name);

    void update(float dt);
    void fixed_update(float dt);
    void render();

    Registry& get_registry() { return m_registry; }

private:
    std::unordered_map<std::string, std::unique_ptr<Scene>> m_scenes;
    Scene* m_active = nullptr;
    std::string m_pending_switch;
    Registry m_registry;
};

} // namespace cf
