#include "Vehicle.h"

#include <cmath>

namespace hca {

void Vehicle::create(PhysicsWorld& world, const VehicleConfig& cfg, const UpgradeLevels& levels, const b2Vec2& spawnPos) {
    destroy(world);
    cfg_ = &cfg;
    levels_ = levels;
    b2World& bw = world.raw();

    const float torqueMult = 1.0f + 0.16f * static_cast<float>(levels.engine);
    const float speedMult = 1.0f + 0.055f * static_cast<float>(levels.engine);
    const float stiffMult = 1.0f + 0.06f * static_cast<float>(levels.suspension);
    const float dampMult = 1.0f + 0.12f * static_cast<float>(levels.suspension);
    const float travelMult = 1.0f + 0.05f * static_cast<float>(levels.suspension);
    const float fuelMult = 1.0f + 0.12f * static_cast<float>(levels.fuel);
    baseTorque_ = cfg.engineTorque * torqueMult;
    targetSpeed_ = cfg.maxSpeed * speedMult;
    capacity_ = cfg.fuelCapacity * fuelMult;
    fuel_ = capacity_;

    // ----- Chassis dynamic body -----
    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.position = spawnPos;
    bd.angle = 0.0f;
    bd.allowSleep = false;
    bd.bullet = false;
    bd.linearDamping = 0.015f;
    bd.angularDamping = 0.22f;
    chassis_ = bw.CreateBody(&bd);

    b2PolygonShape chassisShape;
    chassisShape.SetAsBox(cfg.bodyHalfW, cfg.bodyHalfH, b2Vec2(0.0f, cfg.bodyYOffset), 0.0f);
    b2FixtureDef fd;
    fd.shape = &chassisShape;
    fd.density = (cfg.mass * 0.82f) / (4.0f * cfg.bodyHalfW * cfg.bodyHalfH);
    fd.friction = 0.38f;
    fd.restitution = 0.03f;
    fd.filter.categoryBits = CAT_CHASSIS;
    fd.filter.maskBits = CAT_TERRAIN;
    fd.userData = makeFixtureUserData(&chassisTag_);
    chassis_->CreateFixture(&fd);

    // Driver head crash sensor: non-solid, only overlaps terrain.
    b2CircleShape headShape;
    headShape.m_p.Set(cfg.headX, cfg.headY);
    headShape.m_radius = cfg.headRadius;
    b2FixtureDef headFd;
    headFd.shape = &headShape;
    headFd.isSensor = true;
    headFd.density = 0.0f;
    headFd.filter.categoryBits = CAT_HEAD;
    headFd.filter.maskBits = CAT_TERRAIN;
    headFd.userData = makeFixtureUserData(&headTag_);
    chassis_->CreateFixture(&headFd);

    // ----- Two spring-damped motor wheels (rear = 0, front = 1) -----
    const float travel = cfg.suspensionTravel * travelMult;
    for (int i = 0; i < 2; ++i) {
        b2Vec2 localWheel(cfg.wheelX[i], cfg.wheelY[i]);
        b2Vec2 wheelWorld = chassis_->GetWorldPoint(localWheel);
        b2BodyDef wd;
        wd.type = b2_dynamicBody;
        wd.position = wheelWorld;
        wd.allowSleep = false;
        wd.angularDamping = 0.04f;
        wheels_[i] = bw.CreateBody(&wd);

        b2CircleShape circle;
        circle.m_radius = cfg.wheelRadius[i];
        b2FixtureDef wf;
        wf.shape = &circle;
        const float area = b2_pi * cfg.wheelRadius[i] * cfg.wheelRadius[i];
        wf.density = (cfg.mass * 0.09f) / std::max(area, 0.01f);
        wf.friction = cfg.grip;
        wf.restitution = 0.02f;
        wf.filter.categoryBits = CAT_WHEEL;
        wf.filter.maskBits = CAT_TERRAIN;
        wf.userData = makeFixtureUserData(&wheelTags_[i]);
        wheels_[i]->CreateFixture(&wf);

        b2WheelJointDef jd;
        jd.Initialize(chassis_, wheels_[i], wheelWorld, b2Vec2(0.0f, 1.0f));
        jd.enableMotor = true;
        jd.motorSpeed = 0.0f;
        jd.maxMotorTorque = baseTorque_;
        jd.stiffness = cfg.suspensionStiffness * stiffMult;
        jd.damping = cfg.suspensionDamping * dampMult;
        jd.enableLimit = true;
        jd.lowerTranslation = -travel;
        jd.upperTranslation = travel;
        joints_[i] = static_cast<b2WheelJoint*>(bw.CreateJoint(&jd));
    }

    chassis_->SetAwake(true);
    wheels_[0]->SetAwake(true);
    wheels_[1]->SetAwake(true);
    wheelGrounded_[0] = wheelGrounded_[1] = false;
    grounded_ = false;
    throttleSmoothed_ = 0.0f;
}

void Vehicle::destroy(PhysicsWorld& world) {
    if (!chassis_ && !wheels_[0] && !wheels_[1]) {
        chassis_ = nullptr; wheels_[0] = wheels_[1] = nullptr; joints_[0] = joints_[1] = nullptr;
        return;
    }
    b2World& bw = world.raw();
    b2Body* oldChassis = chassis_;
    b2Body* oldWheels[2] = {wheels_[0], wheels_[1]};
    chassis_ = nullptr;
    wheels_[0] = wheels_[1] = nullptr;
    joints_[0] = joints_[1] = nullptr;
    // Destroying each wheel body automatically destroys its attached wheel
    // joint; the chassis is destroyed last so no dangling bodies remain.
    for (int i = 0; i < 2; ++i)
        if (oldWheels[i]) bw.DestroyBody(oldWheels[i]);
    if (oldChassis) bw.DestroyBody(oldChassis);
    grounded_ = false;
    wheelGrounded_[0] = wheelGrounded_[1] = false;
}

void Vehicle::updateControls(const VehicleInput& input, bool engineOn, float dt) {
    if (!chassis_) return;
    float throttleTarget = 0.0f;
    for (int i = 0; i < 2; ++i) {
        if (!joints_[i]) continue;
        float motorSpeed = 0.0f;
        float torque = baseTorque_ * 0.065f;
        if (!engineOn) {
            motorSpeed = 0.0f;
            torque = baseTorque_ * 0.55f; // hold brake after crash / finish
        } else if (input.accelerate) {
            motorSpeed = -targetSpeed_ / cfg_->wheelRadius[i];
            torque = baseTorque_;
            throttleTarget = 1.0f;
        } else if (input.brake) {
            motorSpeed = (targetSpeed_ * 0.72f) / cfg_->wheelRadius[i];
            torque = baseTorque_ * 0.95f;
            throttleTarget = -0.80f;
        }
        joints_[i]->SetMotorSpeed(motorSpeed);
        joints_[i]->SetMaxMotorTorque(torque);
    }
    throttleSmoothed_ += (throttleTarget - throttleSmoothed_) * expSmooth(9.0f, dt);
}

void Vehicle::postStep(PhysicsWorld& world) {
    wheelGrounded_[0] = wheelGrounded_[1] = false;
    if (!chassis_) { grounded_ = false; return; }
    // Ground state from real Box2D contacts (robust on steep slopes).
    for (b2Contact* c = world.raw().GetContactList(); c; c = c->GetNext()) {
        if (!c->IsTouching() || !c->IsEnabled()) continue;
        b2Fixture* fa = c->GetFixtureA();
        b2Fixture* fb = c->GetFixtureB();
        auto* ta = fixtureTag(fa);
        auto* tb = fixtureTag(fb);
        if (!ta || !tb) continue;
        auto check = [this](const FixtureTag* wheelTag, const FixtureTag* other) {
            if (wheelTag->type == FixtureTag::Wheel && other->type == FixtureTag::Ground)
                wheelGrounded_[wheelTag->index] = true;
        };
        check(ta, tb);
        check(tb, ta);
    }
    grounded_ = wheelGrounded_[0] || wheelGrounded_[1];
}

b2Vec2 Vehicle::worldPoint(float localX, float localY) const {
    if (!chassis_) return b2Vec2(localX, localY);
    return chassis_->GetWorldPoint(b2Vec2(localX, localY));
}

b2Vec2 Vehicle::wheelPosition(int index) const {
    if (index < 0 || index > 1 || !wheels_[index]) return b2Vec2(0, 0);
    return wheels_[index]->GetPosition();
}

float Vehicle::wheelAngle(int index) const {
    if (index < 0 || index > 1 || !wheels_[index]) return 0.0f;
    return wheels_[index]->GetAngle();
}

float Vehicle::wheelOmega() const {
    float sum = 0.0f;
    for (int i = 0; i < 2; ++i) if (wheels_[i]) sum += std::fabs(wheels_[i]->GetAngularVelocity());
    return sum * 0.5f;
}

float Vehicle::suspensionOffset(int index) const {
    if (!chassis_ || index < 0 || index > 1 || !wheels_[index] || !cfg_) return 0.0f;
    const b2Vec2 anchor = chassis_->GetWorldPoint(b2Vec2(cfg_->wheelX[index], cfg_->wheelY[index]));
    return anchor.y - wheels_[index]->GetPosition().y;
}

bool Vehicle::consumeFuel(float dt, bool throttle) {
    if (!cfg_) return true;
    // Idle burns 36% of the full-throttle rate; full throttle burns cfg.fuelBurn/s.
    const float rate = cfg_->fuelBurn * (throttle ? 1.0f : 0.36f);
    fuel_ = std::max(0.0f, fuel_ - rate * dt);
    return fuel_ > 0.0f;
}

void Vehicle::addFuel(float amount) {
    fuel_ = std::min(capacity_, fuel_ + std::max(0.0f, amount));
}

} // namespace hca
