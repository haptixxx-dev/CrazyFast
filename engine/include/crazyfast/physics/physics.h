#pragma once

#include <box2d/box2d.h>
#include <glm/vec2.hpp>
#include <entt/entt.hpp>

namespace cf {

struct RigidBody {
    b2BodyId body_id = b2_nullBodyId;
    bool is_sensor = false;
};

struct BoxCollider {
    glm::vec2 half_extents = {0.5f, 0.5f};
    float density = 1.0f;
    float friction = 0.3f;
    float restitution = 0.0f;
};

struct CircleCollider {
    float radius = 0.5f;
    float density = 1.0f;
    float friction = 0.3f;
    float restitution = 0.0f;
};

class PhysicsWorld {
public:
    PhysicsWorld(glm::vec2 gravity = {0.0f, 9.81f});
    ~PhysicsWorld();

    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

    void step(float dt, int sub_steps = 4);

    b2BodyId create_static_body(glm::vec2 position, float rotation = 0.0f);
    b2BodyId create_dynamic_body(glm::vec2 position, float rotation = 0.0f);
    b2BodyId create_kinematic_body(glm::vec2 position, float rotation = 0.0f);

    void add_box(b2BodyId body, glm::vec2 half_extents, float density = 1.0f,
                 float friction = 0.3f, float restitution = 0.0f);
    void add_circle(b2BodyId body, float radius, float density = 1.0f,
                    float friction = 0.3f, float restitution = 0.0f);

    void destroy_body(b2BodyId body);

    void sync_to_ecs(entt::registry& registry);

    b2WorldId get_world() const { return m_world; }

    void set_pixels_per_meter(float ppm) { m_ppm = ppm; }
    float get_pixels_per_meter() const { return m_ppm; }

private:
    b2WorldId m_world;
    float m_ppm = 50.0f;
};

} // namespace cf
