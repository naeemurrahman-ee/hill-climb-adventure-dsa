#pragma once

// Particle effects, floating score popups and finish-line confetti.
// All storage uses the custom DSA DynamicArray.
#include "Camera.h"
#include "Common.h"
#include "DSA.h"
#include "GraphicsUtil.h"

#include <string>

namespace hca {

class Effects {
public:
    void clear();
    void update(float dt);
    void draw(sf::RenderTarget& rt, const Camera& cam, const sf::Font& font) const;

    // World-space emitters.
    void dust(const Vec2& pos, const Vec2& baseVel, float dir, sf::Color color, int count, float power = 1.0f);
    void smoke(const Vec2& pos, float scale, sf::Color color, float alpha = 120.0f);
    void sparks(const Vec2& pos, int count, sf::Color color);
    void coinBurst(const Vec2& pos, sf::Color color);
    void fuelBurst(const Vec2& pos);
    void popup(const std::string& text, const Vec2& pos, sf::Color color);
    // Screen-space celebration confetti (finish line / big stunts).
    void confetti(int count, Vec2 fromTopCenter = Vec2(640.0f, 80.0f), float spread = 520.0f);

    std::size_t particleCount() const { return particles_.size(); }
    std::size_t activePopups() const { return popups_.size(); }

private:
    enum Kind { Dust = 0, Smoke, Spark, Glow, Confetti, Ribbon };

    struct Particle {
        Vec2 pos, vel;
        float life = 1.0f, maxLife = 1.0f;
        float size = 0.1f;
        float gravity = 0.0f;
        float drag = 0.0f;
        float rotation = 0.0f, spin = 0.0f;
        float growth = 0.0f;
        sf::Uint8 kind = Dust;
        sf::Color color;
        bool screen = false; // screen-space pixel coordinates when true
    };
    struct Popup {
        std::string text;
        Vec2 pos;
        float life = 0.0f, maxLife = 1.0f;
        sf::Color color;
        float size = 30.0f;
    };

    void addParticle(const Particle& p);
    static void updateOne(Particle& p, float dt);

    dsa::DynamicArray<Particle> particles_;
    dsa::DynamicArray<Popup> popups_;
    Rng rng_{0xA113F00Du};
};

} // namespace hca
