#pragma once

// Hill Climb Adventure - shared types, math helpers and constants.
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace hca {

constexpr float VIRTUAL_W = 1280.0f;
constexpr float VIRTUAL_H = 720.0f;
constexpr float FIXED_DT = 1.0f / 60.0f;
constexpr float PPM = 36.0f; // base pixels per metre at zoom 1
constexpr float PI = 3.14159265358979f;
constexpr float TAU = 6.28318530717959f;

inline float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float smoothstep(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
inline float rad(float degrees) { return degrees * PI / 180.0f; }
inline float deg(float radians) { return radians * 180.0f / PI; }
inline float approach(float current, float target, float maxDelta) {
    if (current < target) return std::min(current + maxDelta, target);
    return std::max(current - maxDelta, target);
}
inline float normAngle(float a) {
    while (a > PI) a -= TAU;
    while (a < -PI) a += TAU;
    return a;
}
inline uint32_t hashU32(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
inline float hash01(uint32_t x) {
    return static_cast<float>(hashU32(x) & 0x00ffffffU) / static_cast<float>(0x01000000U);
}

// ---------------------------------------------------------------------------
// Lightweight 2D vector for rendering / gameplay code (Box2D uses b2Vec2).
// ---------------------------------------------------------------------------
struct Vec2 {
    float x = 0.0f, y = 0.0f;
    Vec2() = default;
    Vec2(float px, float py) : x(px), y(py) {}
    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    Vec2 operator/(float s) const { return {x / s, y / s}; }
    Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }
    Vec2& operator-=(const Vec2& o) { x -= o.x; y -= o.y; return *this; }
    float lengthSq() const { return x * x + y * y; }
    float length() const { return std::sqrt(lengthSq()); }
    Vec2 normalized() const { float l = length(); return l > 0.0001f ? Vec2(x / l, y / l) : Vec2(0, 0); }
    float dot(const Vec2& o) const { return x * o.x + y * o.y; }
};
inline Vec2 operator*(float s, const Vec2& v) { return {v.x * s, v.y * s}; }
inline Vec2 fromB2(const b2Vec2& v) { return {v.x, v.y}; }
inline b2Vec2 toB2(const Vec2& v) { return {v.x, v.y}; }
inline sf::Vector2f toSf(const Vec2& v) { return {v.x, v.y}; }
inline sf::Color lerpColor(const sf::Color& a, const sf::Color& b, float t) {
    t = clampf(t, 0.0f, 1.0f);
    return sf::Color(static_cast<sf::Uint8>(lerpf(a.r, b.r, t)), static_cast<sf::Uint8>(lerpf(a.g, b.g, t)),
                     static_cast<sf::Uint8>(lerpf(a.b, b.b, t)), static_cast<sf::Uint8>(lerpf(a.a, b.a, t)));
}
inline sf::Color withAlpha(sf::Color c, int alpha) {
    c.a = static_cast<sf::Uint8>(std::max(0, std::min(255, alpha)));
    return c;
}
inline sf::Color shade(sf::Color c, float factor) {
    return sf::Color(static_cast<sf::Uint8>(clampf(c.r * factor, 0.f, 255.f)),
                     static_cast<sf::Uint8>(clampf(c.g * factor, 0.f, 255.f)),
                     static_cast<sf::Uint8>(clampf(c.b * factor, 0.f, 255.f)), c.a);
}

struct Rectf {
    float x = 0, y = 0, w = 0, h = 0;
    Rectf() = default;
    Rectf(float px, float py, float pw, float ph) : x(px), y(py), w(pw), h(ph) {}
    bool contains(float px, float py) const { return px >= x && px <= x + w && py >= y && py <= y + h; }
    float right() const { return x + w; }
    float bottom() const { return y + h; }
    float cx() const { return x + w * 0.5f; }
    float cy() const { return y + h * 0.5f; }
};
inline sf::FloatRect toSf(const Rectf& r) { return sf::FloatRect(r.x, r.y, r.w, r.h); }

inline float expSmooth(float rate, float dt) { return 1.0f - std::exp(-rate * dt); }

// ---------------------------------------------------------------------------
// Small deterministic RNG (xorshift32) used for terrain, items and particles.
// ---------------------------------------------------------------------------
class Rng {
public:
    explicit Rng(uint32_t seed = 0x9e3779b9U) : state_(seed ? seed : 0x12345678U) {}
    uint32_t nextU32() {
        state_ ^= state_ << 13; state_ ^= state_ >> 17; state_ ^= state_ << 5;
        return state_;
    }
    float unit() { return static_cast<float>(nextU32() & 0x00ffffffU) / static_cast<float>(0x01000000U); }
    float range(float lo, float hi) { return lo + (hi - lo) * unit(); }
    int rangeInt(int lo, int hi) { // inclusive
        if (hi <= lo) return lo;
        return lo + static_cast<int>(nextU32() % static_cast<uint32_t>(hi - lo + 1));
    }
    bool chance(float p) { return unit() < p; }
    void reseed(uint32_t seed) { state_ = seed ? seed : 0x12345678U; }
private:
    uint32_t state_;
};

// ---------------------------------------------------------------------------
// Smooth 1D value noise + fractal Brownian motion (procedural terrain helper).
// Interpolates hashed lattice values with a smoothstep curve -> no sharp joints.
// ---------------------------------------------------------------------------
inline float hashToSigned(uint32_t x) { return hash01(x) * 2.0f - 1.0f; }
inline float valueNoise1(float x, uint32_t seed) {
    float fx = std::floor(x);
    int i = static_cast<int>(fx);
    float f = x - fx;
    float a = hashToSigned(static_cast<uint32_t>(i) * 374761393U + seed);
    float b = hashToSigned(static_cast<uint32_t>(i + 1) * 374761393U + seed);
    float t = f * f * f * (f * (f * 6.0f - 15.0f) + 10.0f);
    return lerpf(a, b, t);
}
inline float fbm1(float x, uint32_t seed, int octaves = 3) {
    float sum = 0.0f, amp = 1.0f, freq = 1.0f, norm = 0.0f;
    for (int o = 0; o < octaves; ++o) {
        sum += valueNoise1(x * freq, seed + static_cast<uint32_t>(o) * 1013U) * amp;
        norm += amp;
        amp *= 0.5f; freq *= 2.03f;
    }
    return sum / std::max(norm, 0.0001f);
}

// ---------------------------------------------------------------------------
// Game identifiers
// ---------------------------------------------------------------------------
enum VehicleId : int {
    VEH_Jeep = 0, VEH_Bike, VEH_Monster, VEH_Sports, VEH_Tractor, VEH_Tank, VEH_Truck, VEH_COUNT
};
enum EnvId : int {
    ENV_Countryside = 0, ENV_Desert, ENV_Forest, ENV_Snow, ENV_Volcano, ENV_Moon, ENV_COUNT
};
enum class UpgradeType : int { Engine = 0, Suspension = 1, Fuel = 2, Count = 3 };
enum class Screen {
    MainMenu, VehicleSelect, Upgrades, EnvironmentSelect, Leaderboard, Settings, Game, GameOver
};
enum class RunPhase { Playing, Crashed, Finished, Over };

// Collision filtering categories used by Box2D fixtures and ground ray casts.
constexpr uint16_t CAT_TERRAIN = 0x0001;
constexpr uint16_t CAT_CHASSIS = 0x0002;
constexpr uint16_t CAT_WHEEL = 0x0004;
constexpr uint16_t CAT_HEAD = 0x0008;

// Gameplay events are buffered in a DSA queue between the physics step and the
// gameplay logic update (see Physics.h / Game.cpp).
enum class GameEventType { CoinPickup, FuelPickup, Crash };
struct GameEvent {
    GameEventType type = GameEventType::CoinPickup;
    int intValue = 0;
    float floatValue = 0.0f;
    Vec2 position;
    Vec2 normal;
    Vec2 velocity;
};

} // namespace hca
