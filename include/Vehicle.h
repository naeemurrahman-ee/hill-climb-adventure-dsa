#pragma once

// Physics-driven vehicle: dynamic chassis + two motorised spring wheels
// (b2WheelJoint), crash sensor, fuel state and control logic.
#include "Common.h"
#include "GameManager.h"
#include "Physics.h"

namespace hca {

struct VehicleInput { bool accelerate = false; bool brake = false; };

class Vehicle {
public:
    Vehicle() = default;

    void create(PhysicsWorld& world, const VehicleConfig& cfg, const UpgradeLevels& levels, const b2Vec2& spawnPos);
    void destroy(PhysicsWorld& world);
    void updateControls(const VehicleInput& input, bool engineOn, float dt);
    void postStep(PhysicsWorld& world);

    bool isCreated() const { return chassis_ != nullptr; }
    bool grounded() const { return grounded_; }
    bool wheelGrounded(int index) const { return index >= 0 && index < 2 ? wheelGrounded_[index] : false; }

    const VehicleConfig& config() const { return *cfg_; }
    const UpgradeLevels& levels() const { return levels_; }
    b2Vec2 position() const { return chassis_ ? chassis_->GetPosition() : b2Vec2(0, 0); }
    float angle() const { return chassis_ ? chassis_->GetAngle() : 0.0f; }
    b2Vec2 velocity() const { return chassis_ ? chassis_->GetLinearVelocity() : b2Vec2(0, 0); }
    float angularVelocity() const { return chassis_ ? chassis_->GetAngularVelocity() : 0.0f; }
    b2Vec2 worldPoint(float localX, float localY) const;
    b2Vec2 wheelPosition(int index) const;
    float wheelAngle(int index) const;
    float wheelRadius(int index) const { return cfg_ ? cfg_->wheelRadius[index] : 0.4f; }

    float speedMps() const { return velocity().Length(); }
    float speedKmh() const { return speedMps() * 3.6f; }
    float fuel() const { return fuel_; }
    float fuelCapacity() const { return capacity_; }
    float fuelFraction() const { return capacity_ > 0.0f ? clampf(fuel_ / capacity_, 0.0f, 1.0f) : 0.0f; }
    float fuelBurnRate() const { return cfg_ ? cfg_->fuelBurn : 1.5f; }
    bool consumeFuel(float dt, bool throttle);
    void addFuel(float amount);
    float pickupFuelAmount() const { return capacity_ * 0.38f; }

    float throttle() const { return throttleSmoothed_; }
    float engineLoad() const { return std::fabs(throttleSmoothed_); }
    float normalizedSpeed() const { return cfg_ ? clampf(speedMps() / std::max(1.0f, cfg_->maxSpeed * 1.35f), 0.0f, 1.0f) : 0.0f; }
    float wheelOmega() const;
    float suspensionOffset(int index) const;

private:
    const VehicleConfig* cfg_ = nullptr;
    UpgradeLevels levels_{};
    b2Body* chassis_ = nullptr;
    b2Body* wheels_[2] = {nullptr, nullptr};
    b2WheelJoint* joints_[2] = {nullptr, nullptr};
    FixtureTag chassisTag_{FixtureTag::Chassis, 0};
    FixtureTag wheelTags_[2] = {{FixtureTag::Wheel, 0}, {FixtureTag::Wheel, 1}};
    FixtureTag headTag_{FixtureTag::Head, 0};

    float fuel_ = 100.0f, capacity_ = 100.0f;
    float baseTorque_ = 500.0f, targetSpeed_ = 24.0f;
    float throttleSmoothed_ = 0.0f;
    bool wheelGrounded_[2] = {false, false};
    bool grounded_ = false;
};

} // namespace hca
