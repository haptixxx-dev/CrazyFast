#include <catch2/catch_test_macros.hpp>
#include <crazyfast/ecs/ecs.h>

TEST_CASE("ECS: create entity with transform", "[ecs]") {
    cf::Registry registry;
    auto entity = registry.create();
    registry.emplace<cf::Transform>(entity, glm::vec2{10.0f, 20.0f}, glm::vec2{1.0f, 1.0f}, 0.0f);

    auto& t = registry.get<cf::Transform>(entity);
    REQUIRE(t.position.x == 10.0f);
    REQUIRE(t.position.y == 20.0f);
}

TEST_CASE("ECS: velocity component", "[ecs]") {
    cf::Registry registry;
    auto entity = registry.create();
    registry.emplace<cf::Velocity>(entity, glm::vec2{5.0f, -3.0f}, 0.0f);

    auto& v = registry.get<cf::Velocity>(entity);
    REQUIRE(v.linear.x == 5.0f);
    REQUIRE(v.linear.y == -3.0f);
}

TEST_CASE("ECS: view iteration", "[ecs]") {
    cf::Registry registry;
    for (int i = 0; i < 100; i++) {
        auto e = registry.create();
        registry.emplace<cf::Transform>(e, glm::vec2{static_cast<float>(i), 0.0f});
    }

    int count = 0;
    auto view = registry.view<cf::Transform>();
    for (auto e : view) {
        count++;
        (void)e;
    }
    REQUIRE(count == 100);
}
