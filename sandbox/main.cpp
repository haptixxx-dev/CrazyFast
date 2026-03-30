#include <crazyfast/core/engine.h>
#include <crazyfast/core/input.h>
#include <crazyfast/graphics/renderer.h>
#include <crazyfast/graphics/camera.h>
#include <crazyfast/ecs/ecs.h>
#include <crazyfast/physics/physics.h>

struct Player {};
struct Ground {};
struct Obstacle {};

class RunnerGame : public cf::Game {
public:
    cf::PhysicsWorld physics{glm::vec2{0.0f, 30.0f}};
    cf::Camera2D camera;
    cf::Registry registry;

    float scroll_speed = 300.0f;
    float distance = 0.0f;
    bool game_over = false;

    cf::Entity player_entity;
    b2BodyId player_body;

    void on_init(cf::Renderer& renderer) override {
        physics.set_pixels_per_meter(50.0f);

        // Player — dynamic body
        player_body = physics.create_dynamic_body({200.0f, 500.0f});
        physics.add_box(player_body, {20.0f, 30.0f}, 2.0f, 0.5f, 0.0f);
        b2Body_SetFixedRotation(player_body, true);

        player_entity = registry.create();
        registry.emplace<cf::Transform>(player_entity, glm::vec2{200.0f, 500.0f}, glm::vec2{40.0f, 60.0f});
        registry.emplace<cf::RigidBody>(player_entity, player_body);
        registry.emplace<Player>(player_entity);

        // Ground segments
        for (int i = 0; i < 40; i++) {
            spawn_ground(static_cast<float>(i) * 100.0f);
        }

        // Initial obstacles
        for (int i = 0; i < 5; i++) {
            spawn_obstacle(800.0f + static_cast<float>(i) * 400.0f);
        }

        camera.position = {640.0f, 360.0f};
    }

    void spawn_ground(float x) {
        auto body = physics.create_static_body({x + 50.0f, 680.0f});
        physics.add_box(body, {50.0f, 20.0f});

        auto e = registry.create();
        registry.emplace<cf::Transform>(e, glm::vec2{x + 50.0f, 680.0f}, glm::vec2{100.0f, 40.0f});
        registry.emplace<cf::RigidBody>(e, body);
        registry.emplace<Ground>(e);
    }

    void spawn_obstacle(float x) {
        auto body = physics.create_static_body({x, 640.0f});
        physics.add_box(body, {15.0f, 40.0f});

        auto e = registry.create();
        registry.emplace<cf::Transform>(e, glm::vec2{x, 640.0f}, glm::vec2{30.0f, 80.0f});
        registry.emplace<cf::RigidBody>(e, body);
        registry.emplace<Obstacle>(e);
    }

    bool is_grounded() {
        b2Vec2 vel = b2Body_GetLinearVelocity(player_body);
        return std::abs(vel.y) < 0.5f;
    }

    void on_update(float dt) override {
        if (game_over) {
            if (cf::Input::key_pressed(SDL_SCANCODE_R)) {
                // Restart would go here — for now just reset flag
                game_over = false;
            }
            return;
        }

        distance += scroll_speed * dt;

        // Jump
        if ((cf::Input::key_pressed(SDL_SCANCODE_SPACE) ||
             cf::Input::key_pressed(SDL_SCANCODE_UP)) && is_grounded()) {
            b2Vec2 impulse = {0.0f, -18.0f};
            b2Body_ApplyLinearImpulseToCenter(player_body, impulse, true);
        }

        // Keep player at fixed x by applying corrective velocity
        b2Vec2 pos = b2Body_GetPosition(player_body);
        float target_x = 200.0f / physics.get_pixels_per_meter();
        b2Vec2 vel = b2Body_GetLinearVelocity(player_body);
        vel.x = (target_x - pos.x) * 10.0f;
        b2Body_SetLinearVelocity(player_body, vel);

        // Scroll ground and obstacles
        scroll_entities<Ground>(dt);
        scroll_entities<Obstacle>(dt);

        // Recycle obstacles that go off-screen
        float furthest_x = 0.0f;
        auto obstacle_view = registry.view<cf::Transform, Obstacle>();
        for (auto e : obstacle_view) {
            auto& t = obstacle_view.get<cf::Transform>(e);
            if (t.position.x > furthest_x) furthest_x = t.position.x;
            if (t.position.x < -100.0f) {
                auto& rb = registry.get<cf::RigidBody>(e);
                float new_x = furthest_x + 300.0f + static_cast<float>(rand() % 200);
                t.position.x = new_x;
                b2Body_SetTransform(rb.body_id,
                    {new_x / physics.get_pixels_per_meter(), t.position.y / physics.get_pixels_per_meter()},
                    b2MakeRot(0.0f));
            }
        }

        // Recycle ground
        auto ground_view = registry.view<cf::Transform, Ground>();
        float max_ground_x = 0.0f;
        for (auto e : ground_view) {
            auto& t = ground_view.get<cf::Transform>(e);
            if (t.position.x > max_ground_x) max_ground_x = t.position.x;
        }
        for (auto e : ground_view) {
            auto& t = ground_view.get<cf::Transform>(e);
            if (t.position.x < -200.0f) {
                auto& rb = registry.get<cf::RigidBody>(e);
                float new_x = max_ground_x + 100.0f;
                t.position.x = new_x;
                b2Body_SetTransform(rb.body_id,
                    {new_x / physics.get_pixels_per_meter(), t.position.y / physics.get_pixels_per_meter()},
                    b2MakeRot(0.0f));
                max_ground_x = new_x;
            }
        }
    }

    template<typename Tag>
    void scroll_entities(float dt) {
        auto view = registry.view<cf::Transform, cf::RigidBody, Tag>();
        for (auto e : view) {
            auto& t = view.template get<cf::Transform>(e);
            auto& rb = view.template get<cf::RigidBody>(e);
            t.position.x -= scroll_speed * dt;
            b2Body_SetTransform(rb.body_id,
                {t.position.x / physics.get_pixels_per_meter(), t.position.y / physics.get_pixels_per_meter()},
                b2MakeRot(0.0f));
        }
    }

    void on_fixed_update(float dt) override {
        if (game_over) return;
        physics.step(dt);
        physics.sync_to_ecs(registry);
    }

    void on_render(cf::Renderer& renderer) override {
        renderer.clear(0.12f, 0.12f, 0.18f);

        // Ground — dark green
        auto ground_view = registry.view<cf::Transform, Ground>();
        for (auto e : ground_view) {
            auto& t = ground_view.get<cf::Transform>(e);
            renderer.draw_quad(t.position, t.scale, {0.2f, 0.6f, 0.2f, 1.0f});
        }

        // Obstacles — red
        auto obstacle_view = registry.view<cf::Transform, Obstacle>();
        for (auto e : obstacle_view) {
            auto& t = obstacle_view.get<cf::Transform>(e);
            renderer.draw_quad(t.position, t.scale, {0.8f, 0.2f, 0.2f, 1.0f});
        }

        // Player — white
        auto& pt = registry.get<cf::Transform>(player_entity);
        renderer.draw_quad(pt.position, pt.scale, {1.0f, 1.0f, 1.0f, 1.0f});
    }

    void on_shutdown() override {}
};

int main(int argc, char* argv[]) {
    cf::Engine engine("CrazyFast Runner", 1280, 720);
    RunnerGame game;
    engine.run(game);
    return 0;
}
