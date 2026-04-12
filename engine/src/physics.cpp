#include <crazyfast/physics/physics.h>
#include <crazyfast/debug/profiler.h>
#include <crazyfast/ecs/ecs.h>

namespace cf {

PhysicsWorld::PhysicsWorld(glm::vec2 gravity) {
    b2WorldDef world_def = b2DefaultWorldDef();
    world_def.gravity = {gravity.x, gravity.y};
    m_world = b2CreateWorld(&world_def);
}

PhysicsWorld::~PhysicsWorld() {
    b2DestroyWorld(m_world);
}

void PhysicsWorld::step(float dt, int sub_steps) {
    CF_PROFILE_SCOPE_N("Physics");
    b2World_Step(m_world, dt, sub_steps);
}

b2BodyId PhysicsWorld::create_static_body(glm::vec2 position, float rotation) {
    b2BodyDef body_def = b2DefaultBodyDef();
    body_def.type = b2_staticBody;
    body_def.position = {position.x / m_ppm, position.y / m_ppm};
    body_def.rotation = b2MakeRot(rotation);
    return b2CreateBody(m_world, &body_def);
}

b2BodyId PhysicsWorld::create_dynamic_body(glm::vec2 position, float rotation) {
    b2BodyDef body_def = b2DefaultBodyDef();
    body_def.type = b2_dynamicBody;
    body_def.position = {position.x / m_ppm, position.y / m_ppm};
    body_def.rotation = b2MakeRot(rotation);
    return b2CreateBody(m_world, &body_def);
}

b2BodyId PhysicsWorld::create_kinematic_body(glm::vec2 position, float rotation) {
    b2BodyDef body_def = b2DefaultBodyDef();
    body_def.type = b2_kinematicBody;
    body_def.position = {position.x / m_ppm, position.y / m_ppm};
    body_def.rotation = b2MakeRot(rotation);
    return b2CreateBody(m_world, &body_def);
}

void PhysicsWorld::add_box(b2BodyId body, glm::vec2 half_extents,
                            float density, float friction, float restitution) {
    b2Polygon box = b2MakeBox(half_extents.x / m_ppm, half_extents.y / m_ppm);
    b2ShapeDef shape_def = b2DefaultShapeDef();
    shape_def.density = density;
    shape_def.friction = friction;
    shape_def.restitution = restitution;
    b2CreatePolygonShape(body, &shape_def, &box);
}

void PhysicsWorld::add_circle(b2BodyId body, float radius,
                               float density, float friction, float restitution) {
    b2Circle circle = {};
    circle.radius = radius / m_ppm;
    b2ShapeDef shape_def = b2DefaultShapeDef();
    shape_def.density = density;
    shape_def.friction = friction;
    shape_def.restitution = restitution;
    b2CreateCircleShape(body, &shape_def, &circle);
}

void PhysicsWorld::destroy_body(b2BodyId body) {
    b2DestroyBody(body);
}

void PhysicsWorld::sync_to_ecs(entt::registry& registry) {
    auto view = registry.view<Transform, RigidBody>();
    for (auto entity : view) {
        auto& transform = view.get<Transform>(entity);
        auto& rb = view.get<RigidBody>(entity);

        b2Vec2 pos = b2Body_GetPosition(rb.body_id);
        b2Rot rot = b2Body_GetRotation(rb.body_id);

        transform.position.x = pos.x * m_ppm;
        transform.position.y = pos.y * m_ppm;
        transform.rotation = b2Rot_GetAngle(rot);
    }
}

} // namespace cf
