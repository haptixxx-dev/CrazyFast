#pragma once

#include <glm/vec2.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace cf {

struct Camera2D {
    glm::vec2 position = {0.0f, 0.0f};
    float zoom = 1.0f;
    float rotation = 0.0f;

    glm::mat4 get_view_projection(float screen_width, float screen_height) const {
        float hw = screen_width * 0.5f / zoom;
        float hh = screen_height * 0.5f / zoom;

        glm::mat4 proj = glm::ortho(-hw, hw, hh, -hh, -1.0f, 1.0f);
        glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(-position, 0.0f));

        if (rotation != 0.0f) {
            view = glm::rotate(view, rotation, glm::vec3(0.0f, 0.0f, 1.0f));
        }

        return proj * view;
    }
};

} // namespace cf
