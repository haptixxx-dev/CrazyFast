#include <catch2/catch_test_macros.hpp>
#include <crazyfast/graphics/camera.h>

TEST_CASE("Camera: default produces valid matrix", "[camera]") {
    cf::Camera2D cam;
    auto vp = cam.get_view_projection(1280.0f, 720.0f);
    // Center of screen should map to origin
    glm::vec4 center = vp * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    REQUIRE(center.x == 0.0f);
    REQUIRE(center.y == 0.0f);
}

TEST_CASE("Camera: zoom changes projection", "[camera]") {
    cf::Camera2D cam;
    auto vp1 = cam.get_view_projection(1280.0f, 720.0f);

    cam.zoom = 2.0f;
    auto vp2 = cam.get_view_projection(1280.0f, 720.0f);

    // At 2x zoom, a point at (100,0) should be further from center in clip space
    glm::vec4 p1 = vp1 * glm::vec4(100.0f, 0.0f, 0.0f, 1.0f);
    glm::vec4 p2 = vp2 * glm::vec4(100.0f, 0.0f, 0.0f, 1.0f);
    REQUIRE(std::abs(p2.x) > std::abs(p1.x));
}
