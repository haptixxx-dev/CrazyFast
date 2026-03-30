#pragma once

#include <entt/entt.hpp>
#include <glm/vec2.hpp>

namespace cf {

struct Transform {
    glm::vec2 position = {0.0f, 0.0f};
    glm::vec2 scale = {1.0f, 1.0f};
    float rotation = 0.0f;
};

struct Velocity {
    glm::vec2 linear = {0.0f, 0.0f};
    float angular = 0.0f;
};

struct Tag {
    std::string name;
};

using Registry = entt::registry;
using Entity = entt::entity;

} // namespace cf
