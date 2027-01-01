#include "Effects.h"

#include <cmath>

namespace hca {

namespace {
constexpr std::size_t MAX_PARTICLES = 1100;
constexpr std::size_t MAX_POPUPS = 24;
} // namespace

void Effects::clear() {
    particles_.clear();
    popups_.clear();
}

void Effects::addParticle(const Particle& p) {
    if (particles_.size() >= MAX_PARTICLES) particles_.eraseSwap(0);
    particles_.push_back(p);
}

void Effects::updateOne(Particle& p, float dt) {
    p.life -= dt;
    p.vel.y -= p.gravity * dt;
    p.vel = p.vel * std::exp(-p.drag * dt);
    p.pos += p.vel * dt;
    p.rotation += p.spin * dt;
    p.size = std::max(0.0f, p.size + p.growth * dt);
}

void Effects::update(float dt) {
    // Compact in place, keeping live particles and preserving relative order.
    std::size_t write = 0;
    for (std::size_t i = 0; i < particles_.size(); ++i) {
        Particle& p = particles_[i];
        updateOne(p, dt);
        if (p.life > 0.0f && p.size > 0.01f) {
            if (write != i) particles_[write] = std::move(p);
            ++write;
        }
    }
    while (particles_.size() > write) particles_.pop_back();

    write = 0;
    for (std::size_t i = 0; i < popups_.size(); ++i) {
        Popup& p = popups_[i];
        p.life -= dt;
        p.pos.y += dt * 1.35f;
        if (p.life > 0.0f) {
            if (write != i) popups_[write] = std::move(p);
            ++write;
        }
    }
    while (popups_.size() > write) popups_.pop_back();
}

void Effects::dust(const Vec2& pos, const Vec2& baseVel, float dir, sf::Color color, int count, float power) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.kind = (i % 3 == 0) ? Smoke : Dust;
        p.pos = {pos.x + rng_.range(-0.32f, 0.32f), pos.y + rng_.range(-0.06f, 0.18f)};
        const float s = rng_.range(0.25f, 1.0f) * power;
        p.vel = {dir * rng_.range(0.4f, 1.9f) * s + baseVel.x * 0.18f,
                 rng_.range(0.5f, 1.9f) * s + std::max(0.0f, baseVel.y) * 0.08f};
        p.maxLife = rng_.range(0.45f, 0.95f);
        p.life = p.maxLife;
        p.size = rng_.range(0.15f, 0.34f) * power;
        p.growth = 0.42f * power;
        p.gravity = 0.9f;
        p.drag = 1.5f;
        p.color = withAlpha(lerpColor(color, sf::Color::White, rng_.range(0.0f, 0.25f)), static_cast<int>(rng_.range(95.0f, 165.0f)));
        addParticle(p);
    }
}

void Effects::smoke(const Vec2& pos, float scale, sf::Color color, float alpha) {
    Particle p;
    p.kind = Smoke;
    p.pos = pos;
    p.vel = {rng_.range(-0.55f, 0.55f) * scale, rng_.range(0.9f, 2.1f) * scale};
    p.maxLife = rng_.range(0.7f, 1.35f);
    p.life = p.maxLife;
    p.size = rng_.range(0.18f, 0.38f) * scale;
    p.growth = 0.50f * scale;
    p.gravity = -0.35f;
    p.drag = 1.1f;
    p.color = withAlpha(color, static_cast<int>(alpha * rng_.range(0.55f, 1.0f)));
    addParticle(p);
}

void Effects::sparks(const Vec2& pos, int count, sf::Color color) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.kind = Spark;
        p.pos = pos;
        const float a = rng_.range(0.35f, 2.8f);
        const float sp = rng_.range(3.2f, 8.8f);
        p.vel = {std::cos(a) * sp * (rng_.chance(0.5f) ? 1.0f : -1.0f), std::sin(a) * sp};
        p.maxLife = rng_.range(0.22f, 0.55f);
        p.life = p.maxLife;
        p.size = rng_.range(0.045f, 0.10f);
        p.gravity = 12.0f;
        p.drag = 0.8f;
        p.color = i % 3 == 0 ? sf::Color(255, 250, 220) : color;
        addParticle(p);
    }
}

void Effects::coinBurst(const Vec2& pos, sf::Color color) {
    for (int i = 0; i < 9; ++i) {
        Particle p;
        p.kind = Glow;
        p.pos = pos;
        const float a = rng_.range(0.0f, TAU);
        const float sp = rng_.range(1.4f, 3.8f);
        p.vel = {std::cos(a) * sp, std::sin(a) * sp + 0.8f};
        p.maxLife = rng_.range(0.30f, 0.55f);
        p.life = p.maxLife;
        p.size = rng_.range(0.07f, 0.14f);
        p.gravity = 4.5f;
        p.drag = 2.2f;
        p.color = i % 2 == 0 ? sf::Color(255, 248, 196) : color;
        addParticle(p);
    }
}

void Effects::fuelBurst(const Vec2& pos) {
    for (int i = 0; i < 8; ++i) {
        Particle p;
        p.kind = Glow;
        p.pos = pos;
        const float a = rng_.range(-0.3f, PI + 0.3f);
        const float sp = rng_.range(1.2f, 3.0f);
        p.vel = {std::cos(a) * sp, std::sin(a) * sp * 1.1f + 0.8f};
        p.maxLife = rng_.range(0.35f, 0.65f);
        p.life = p.maxLife;
        p.size = rng_.range(0.08f, 0.16f);
        p.gravity = 2.5f;
        p.drag = 2.0f;
        p.color = i % 2 == 0 ? sf::Color(132, 240, 124) : sf::Color(220, 255, 204);
        addParticle(p);
    }
}

void Effects::popup(const std::string& text, const Vec2& pos, sf::Color color) {
    if (popups_.size() >= MAX_POPUPS) popups_.eraseSwap(0);
    Popup p;
    p.text = text;
    p.pos = pos;
    p.maxLife = 1.25f;
    p.life = p.maxLife;
    p.color = color;
    popups_.push_back(std::move(p));
}

void Effects::confetti(int count, Vec2 fromTopCenter, float spread) {
    static const sf::Color palette[] = {sf::Color(255, 206, 70), sf::Color(255, 104, 84), sf::Color(112, 214, 255),
                                        sf::Color(140, 232, 120), sf::Color(206, 144, 255), sf::Color(255, 246, 214)};
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.screen = true;
        p.kind = (i % 5 == 0) ? Ribbon : Confetti;
        p.pos = {fromTopCenter.x + rng_.range(-spread * 0.5f, spread * 0.5f), fromTopCenter.y + rng_.range(-90.0f, 60.0f)};
        p.vel = {rng_.range(-140.0f, 140.0f), rng_.range(140.0f, 430.0f)};
        p.maxLife = rng_.range(1.7f, 3.1f);
        p.life = p.maxLife;
        p.size = rng_.range(7.0f, 13.0f);
        p.gravity = -150.0f;
        p.drag = 1.25f;
        p.rotation = rng_.range(0.0f, TAU);
        p.spin = rng_.range(-9.0f, 9.0f);
        p.color = palette[rng_.rangeInt(0, 5)];
        addParticle(p);
    }
}

void Effects::draw(sf::RenderTarget& rt, const Camera& cam, const sf::Font& font) const {
    const float ppm = cam.scale();
    // World-space particles first.
    for (const Particle& p : particles_) {
        if (p.screen) continue;
        const float t = clampf(p.life / p.maxLife, 0.0f, 1.0f);
        const Vec2 sp = cam.worldToScreen(p.pos);
        if (sp.x < -80.0f || sp.x > VIRTUAL_W + 80.0f || sp.y < -80.0f || sp.y > VIRTUAL_H + 80.0f) continue;
        const float r = std::max(1.0f, p.size * ppm);
        switch (p.kind) {
        case Dust:
        case Smoke: {
            const float fade = p.kind == Smoke ? t * t : t;
            sf::CircleShape c(r, 18);
            c.setOrigin(r, r);
            c.setPosition(static_cast<float>(sp.x), static_cast<float>(sp.y));
            c.setFillColor(withAlpha(p.color, static_cast<int>(p.color.a * fade)));
            rt.draw(c);
            break;
        }
        case Spark: {
            const Vec2 tail = sp - Vec2(p.vel.x, -p.vel.y) * ppm * 0.035f;
            sf::RectangleShape line({std::max(4.0f, r * 5.0f * t + 3.0f), std::max(1.6f, r)});
            const float dx = (sp.x - tail.x);
            const float dy = -(sp.y - tail.y);
            line.setOrigin(line.getSize().x, line.getSize().y * 0.5f);
            line.setPosition(static_cast<float>(sp.x), static_cast<float>(sp.y));
            line.setRotation(deg(std::atan2(dy, dx)));
            line.setFillColor(withAlpha(p.color, static_cast<int>(255 * clampf(t * 1.6f, 0.0f, 1.0f))));
            rt.draw(line);
            break;
        }
        case Glow: {
            sf::CircleShape c(r, 14);
            c.setOrigin(r, r);
            c.setPosition(static_cast<float>(sp.x), static_cast<float>(sp.y));
            c.setRotation(45.0f);
            c.setFillColor(withAlpha(p.color, static_cast<int>(p.color.a * t)));
            rt.draw(c);
            break;
        }
        default: break;
        }
    }
    // Screen-space confetti.
    for (const Particle& p : particles_) {
        if (!p.screen) continue;
        const float t = clampf(p.life / p.maxLife, 0.0f, 1.0f);
        const float sway = std::sin(p.rotation * 1.7f) * p.size * 0.8f;
        sf::RectangleShape rect(p.kind == Ribbon ? sf::Vector2f(p.size * 1.5f, p.size * 0.38f)
                                                 : sf::Vector2f(p.size, p.size * 0.62f));
        rect.setOrigin(rect.getSize().x * 0.5f, rect.getSize().y * 0.5f);
        rect.setPosition(static_cast<float>(p.pos.x + sway), static_cast<float>(p.pos.y));
        rect.setRotation(deg(p.rotation));
        rect.setFillColor(withAlpha(p.color, static_cast<int>(255 * clampf(t * 2.2f, 0.0f, 1.0f))));
        rt.draw(rect);
    }
    // Floating score popups.
    for (const Popup& p : popups_) {
        const float t = clampf(p.life / p.maxLife, 0.0f, 1.0f);
        const Vec2 sp = cam.worldToScreen(p.pos);
        const float pop = t > 0.86f ? lerpf(1.25f, 1.0f, (1.0f - t) / 0.14f) : 1.0f;
        const unsigned size = static_cast<unsigned>(std::max(12.0f, p.size * pop));
        const sf::Color col = withAlpha(p.color, static_cast<int>(255 * clampf(t * 2.5f, 0.0f, 1.0f)));
        drawText(rt, font, p.text, static_cast<float>(sp.x), static_cast<float>(sp.y), size, col, TextAlign::Center,
                 std::max(2.0f, size * 0.10f), sf::Color(24, 22, 36, col.a), false);
    }
}

} // namespace hca
