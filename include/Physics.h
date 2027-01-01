#pragma once

// Box2D wrapper: owns the b2World, steps it with a fixed timestep and forwards
// driver-head impacts into the gameplay event queue through a contact listener.
#include "Common.h"
#include "DSA.h"

#include <memory>

namespace hca {

// Tag stored in every fixture's user data so callbacks can identify it in O(1).
struct FixtureTag {
    enum Type { Ground, Chassis, Wheel, Head };
    Type type = Ground;
    int index = 0;
};

// Box2D 2.4 stores fixture user data as an integer-sized pointer slot.
inline b2FixtureUserData makeFixtureUserData(void* p) {
    b2FixtureUserData data;
    data.pointer = reinterpret_cast<uintptr_t>(p);
    return data;
}
inline FixtureTag* fixtureTag(b2Fixture* fixture) {
    return fixture ? reinterpret_cast<FixtureTag*>(fixture->GetUserData().pointer) : nullptr;
}

class ContactListener : public b2ContactListener {
public:
    explicit ContactListener(dsa::Queue<GameEvent>* eventQueue) : events_(eventQueue) {}
    void BeginContact(b2Contact* contact) override;
private:
    dsa::Queue<GameEvent>* events_;
};

class PhysicsWorld {
public:
    explicit PhysicsWorld(dsa::Queue<GameEvent>* eventQueue);
    void reset(float gravity);
    void step(float dt) { world_->Step(dt, 8, 3); }

    b2World& raw() { return *world_; }
    const b2World& raw() const { return *world_; }

    // Downward ray query against terrain only (used for wheel ground contact).
    bool raycastGround(const Vec2& from, const Vec2& to, Vec2* hitPoint = nullptr,
                       Vec2* hitNormal = nullptr);

private:
    dsa::Queue<GameEvent>* events_;
    std::unique_ptr<b2World> world_;
    ContactListener listener_;
};

} // namespace hca
