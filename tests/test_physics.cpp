#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <crazyfast/physics/physics.h>
#include <crazyfast/ecs/ecs.h>

TEST_CASE("Physics: world creation", "[physics]") {
    cf::PhysicsWorld world({0.0f, 10.0f});
    REQUIRE(b2World_IsValid(world.get_world()));
}

TEST_CASE("Physics: dynamic body falls", "[physics]") {
    cf::PhysicsWorld world({0.0f, 10.0f});
    auto body = world.create_dynamic_body({0.0f, 0.0f});
    world.add_box(body, {10.0f, 10.0f});

    float initial_y = b2Body_GetPosition(body).y;
    for (int i = 0; i < 60; i++) {
        world.step(1.0f / 60.0f);
    }
    float final_y = b2Body_GetPosition(body).y;

    REQUIRE(final_y > initial_y); // should have fallen
}

TEST_CASE("Physics: static body stays put", "[physics]") {
    cf::PhysicsWorld world({0.0f, 10.0f});
    auto body = world.create_static_body({5.0f, 5.0f});
    world.add_box(body, {10.0f, 10.0f});

    for (int i = 0; i < 60; i++) {
        world.step(1.0f / 60.0f);
    }

    b2Vec2 pos = b2Body_GetPosition(body);
    float ppm = world.get_pixels_per_meter();
    REQUIRE_THAT(static_cast<double>(pos.x), Catch::Matchers::WithinAbs(5.0 / ppm, 0.01));
    REQUIRE_THAT(static_cast<double>(pos.y), Catch::Matchers::WithinAbs(5.0 / ppm, 0.01));
}

TEST_CASE("Physics: sync to ECS", "[physics]") {
    cf::PhysicsWorld world({0.0f, 10.0f});
    cf::Registry registry;

    auto body = world.create_dynamic_body({100.0f, 0.0f});
    world.add_box(body, {10.0f, 10.0f});

    auto entity = registry.create();
    registry.emplace<cf::Transform>(entity, glm::vec2{100.0f, 0.0f});
    registry.emplace<cf::RigidBody>(entity, body);

    for (int i = 0; i < 30; i++) {
        world.step(1.0f / 60.0f);
    }
    world.sync_to_ecs(registry);

    auto& t = registry.get<cf::Transform>(entity);
    REQUIRE(t.position.y > 0.0f); // gravity pulled it down
}
