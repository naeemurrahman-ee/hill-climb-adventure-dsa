#include "Physics.h"

namespace hca {

void ContactListener::BeginContact(b2Contact* contact) {
    b2Fixture* a = contact->GetFixtureA();
    b2Fixture* b = contact->GetFixtureB();
    auto* ta = fixtureTag(a);
    auto* tb = fixtureTag(b);
    if (!ta || !tb) return;
    const bool headGround = (ta->type == FixtureTag::Head && tb->type == FixtureTag::Ground) ||
                            (tb->type == FixtureTag::Head && ta->type == FixtureTag::Ground);
    if (headGround) {
        b2WorldManifold manifold;
        contact->GetWorldManifold(&manifold);
        GameEvent ev;
        ev.type = GameEventType::Crash;
        ev.intValue = 0;
        ev.position = fromB2(a->GetBody()->GetPosition());
        ev.normal = fromB2(manifold.normal);
        events_->enqueue(ev);
    }
}

namespace {
class GroundRayCallback : public b2RayCastCallback {
public:
    bool hit = false;
    Vec2 point, normal;
    float ReportFixture(b2Fixture* fixture, const b2Vec2& p, const b2Vec2& n, float fraction) override {
        FixtureTag* tag = fixtureTag(fixture);
        if (!tag || tag->type != FixtureTag::Ground) return -1.0f;
        hit = true;
        point = fromB2(p);
        normal = fromB2(n);
        return fraction; // closest terrain hit
    }
};
} // namespace

PhysicsWorld::PhysicsWorld(dsa::Queue<GameEvent>* eventQueue)
    : events_(eventQueue), listener_(eventQueue) {
    reset(-9.8f);
}

void PhysicsWorld::reset(float gravity) {
    world_ = std::make_unique<b2World>(b2Vec2(0.0f, gravity));
    world_->SetAllowSleeping(true);
    world_->SetContactListener(&listener_);
}

bool PhysicsWorld::raycastGround(const Vec2& from, const Vec2& to, Vec2* hitPoint, Vec2* hitNormal) {
    GroundRayCallback cb;
    world_->RayCast(&cb, toB2(from), toB2(to));
    if (cb.hit) {
        if (hitPoint) *hitPoint = cb.point;
        if (hitNormal) *hitNormal = cb.normal;
    }
    return cb.hit;
}

} // namespace hca
