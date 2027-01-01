#include "VehicleArt.h"
#include "GraphicsUtil.h"

#include <cmath>
#include <vector>

namespace hca {
namespace {

struct Canvas {
    sf::RenderTarget& rt;
    const VehicleConfig& cfg;
    sf::Vector2f pos;
    float ppm;
    float angle;
    float ca, sa;
    Canvas(sf::RenderTarget& target, const VehicleConfig& c, sf::Vector2f p, float pixelsPerMetre, float a)
        : rt(target), cfg(c), pos(p), ppm(pixelsPerMetre), angle(a), ca(std::cos(a)), sa(std::sin(a)) {}
    sf::Vector2f P(float lx, float ly) const {
        return {pos.x + (lx * ca - ly * sa) * ppm, pos.y - (lx * sa + ly * ca) * ppm};
    }
    float L(float metres) const { return metres * ppm; }
    float rotDeg() const { return -angle * 180.0f / PI; }
    sf::Color dark() const { return shade(cfg.secondary, 0.48f); }
};

sf::Color lighten(sf::Color c, float amount) { return lerpColor(c, sf::Color::White, amount); }
sf::Color darken(sf::Color c, float factor) { return shade(c, factor); }

void linePx(sf::RenderTarget& rt, sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color) {
    sf::Vector2f d = b - a;
    const float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.01f) return;
    sf::RectangleShape r({len, std::max(1.0f, thickness)});
    r.setOrigin(len * 0.5f, std::max(1.0f, thickness) * 0.5f);
    r.setPosition((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
    r.setRotation(std::atan2(d.y, d.x) * 180.0f / PI);
    r.setFillColor(color);
    rt.draw(r);
}

void poly(Canvas& cv, std::initializer_list<sf::Vector2f> local, sf::Color fill, float outlinePx = 2.0f,
          sf::Color outlineColor = sf::Color::Transparent) {
    sf::ConvexShape shape;
    shape.setPointCount(local.size());
    int i = 0;
    for (const auto& pt : local) shape.setPoint(i++, cv.P(pt.x, pt.y));
    shape.setFillColor(fill);
    if (outlinePx > 0.0f) {
        shape.setOutlineThickness(outlinePx);
        shape.setOutlineColor(outlineColor == sf::Color::Transparent ? cv.dark() : outlineColor);
    }
    cv.rt.draw(shape);
}

// Local rounded rectangle. x,y = bottom-left in metres, y is up.
void rrect(Canvas& cv, float x, float y, float w, float h, float radius, sf::Color fill, float outlinePx = 0.0f,
           sf::Color outlineColor = sf::Color::Transparent) {
    radius = std::max(0.0f, std::min(radius, std::min(w, h) * 0.5f));
    const int seg = 4;
    sf::ConvexShape shape;
    const std::size_t n = static_cast<std::size_t>(4 * (seg + 1));
    shape.setPointCount(n);
    const float cxs[4] = {x + radius, x + w - radius, x + w - radius, x + radius};
    const float cys[4] = {y + radius, y + radius, y + h - radius, y + h - radius};
    const float startDeg[4] = {180.0f, 270.0f, 0.0f, 90.0f};
    int idx = 0;
    for (int c = 0; c < 4; ++c) {
        for (int s = 0; s <= seg; ++s) {
            const float a = (startDeg[c] + 90.0f * static_cast<float>(s) / static_cast<float>(seg)) * PI / 180.0f;
            shape.setPoint(idx++, cv.P(cxs[c] + std::cos(a) * radius, cys[c] + std::sin(a) * radius));
        }
    }
    shape.setFillColor(fill);
    if (outlinePx > 0.0f) {
        shape.setOutlineThickness(outlinePx);
        shape.setOutlineColor(outlineColor == sf::Color::Transparent ? cv.dark() : outlineColor);
    }
    cv.rt.draw(shape);
}

void disk(Canvas& cv, float lx, float ly, float r, sf::Color fill, float outlinePx = 0.0f, sf::Color outlineColor = sf::Color::Transparent) {
    const sf::Vector2f c = cv.P(lx, ly);
    const float rr = std::max(0.5f, cv.L(r));
    sf::CircleShape shape(rr, 28);
    shape.setOrigin(rr, rr);
    shape.setPosition(c);
    shape.setFillColor(fill);
    if (outlinePx > 0.0f) {
        shape.setOutlineThickness(outlinePx);
        shape.setOutlineColor(outlineColor == sf::Color::Transparent ? cv.dark() : outlineColor);
    }
    cv.rt.draw(shape);
}

void ellipseLocal(Canvas& cv, float lx, float ly, float rx, float ry, sf::Color fill) {
    sf::CircleShape shape(1.0f, 24);
    shape.setOrigin(1.0f, 1.0f);
    shape.setScale(cv.L(rx), cv.L(ry));
    shape.setPosition(cv.P(lx, ly));
    shape.setRotation(cv.rotDeg());
    shape.setFillColor(fill);
    cv.rt.draw(shape);
}

// Thick rounded line ("capsule") used for arms, legs, roll bars, pipes.
void capsule(Canvas& cv, float x1, float y1, float x2, float y2, float thick, sf::Color fill,
             float outlinePx = 1.6f, sf::Color outlineColor = sf::Color::Transparent) {
    const sf::Vector2f a = cv.P(x1, y1), b = cv.P(x2, y2);
    const float t = std::max(1.2f, cv.L(thick));
    if (outlinePx > 0.0f) {
        const sf::Color oc = outlineColor == sf::Color::Transparent ? cv.dark() : outlineColor;
        sf::CircleShape ca(t * 0.5f + outlinePx, 16), cb(t * 0.5f + outlinePx, 16);
        ca.setOrigin(t * 0.5f + outlinePx, t * 0.5f + outlinePx); ca.setPosition(a); ca.setFillColor(oc);
        cb.setOrigin(t * 0.5f + outlinePx, t * 0.5f + outlinePx); cb.setPosition(b); cb.setFillColor(oc);
        cv.rt.draw(ca); cv.rt.draw(cb);
        linePx(cv.rt, a, b, t + outlinePx * 2.0f, oc);
    }
    sf::CircleShape ca(t * 0.5f, 16), cb(t * 0.5f, 16);
    ca.setOrigin(t * 0.5f, t * 0.5f); ca.setPosition(a); ca.setFillColor(fill);
    cb.setOrigin(t * 0.5f, t * 0.5f); cb.setPosition(b); cb.setFillColor(fill);
    cv.rt.draw(ca); cv.rt.draw(cb);
    linePx(cv.rt, a, b, t, fill);
}

// ---------------------------------------------------------------------------
// Wheels (drawn in world/screen space so they can spin independently)
// ---------------------------------------------------------------------------
void wheelAt(sf::RenderTarget& rt, float cx, float cy, float radiusPx, float physicsAngle,
             sf::Color rimColor, sf::Color tireColor, float ppm) {
    const float R = radiusPx;
    const float rotDeg = -physicsAngle * 180.0f / PI;
    auto circle = [&](float r, sf::Color color, float outline = 0, sf::Color oc = sf::Color::Transparent) {
        sf::CircleShape s(r, 36);
        s.setOrigin(r, r); s.setPosition(cx, cy); s.setFillColor(color);
        if (outline > 0) { s.setOutlineThickness(outline); s.setOutlineColor(oc); }
        rt.draw(s);
    };
    circle(R, sf::Color(20, 19, 25));
    circle(R * 0.93f, tireColor);
    circle(R * 0.80f, shade(tireColor, 0.82f));
    // Chunky tread blocks around the outer belt, rotating with the wheel.
    const int treads = 14;
    for (int k = 0; k < treads; ++k) {
        const float a = physicsAngle + static_cast<float>(k) * TAU / treads;
        const float dx = std::cos(a), dy = -std::sin(a);
        sf::RectangleShape block({R * 0.25f, std::max(2.0f, R * 0.16f)});
        block.setOrigin(R * 0.125f, std::max(2.0f, R * 0.16f) * 0.5f);
        block.setPosition(cx + dx * R * 0.86f, cy + dy * R * 0.86f);
        block.setRotation(-a * 180.0f / PI);
        block.setFillColor(sf::Color(58, 54, 64));
        rt.draw(block);
    }
    // Rim well and five spokes.
    circle(R * 0.62f, shade(rimColor, 0.42f));
    circle(R * 0.56f, sf::Color(35, 37, 48));
    const int spokes = 5;
    for (int k = 0; k < spokes; ++k) {
        const float a = physicsAngle + static_cast<float>(k) * TAU / spokes + 0.25f;
        const sf::Vector2f p0(cx, cy);
        const sf::Vector2f p1(cx + std::cos(a) * R * 0.55f, cy - std::sin(a) * R * 0.55f);
        linePx(rt, p0, p1, std::max(2.0f, R * 0.15f), rimColor);
    }
    circle(R * 0.24f, rimColor);
    circle(R * 0.11f, sf::Color(46, 48, 60));
    // Tiny specular arc on the tyre.
    sf::CircleShape shine(R * 0.97f, 36);
    shine.setOrigin(R * 0.97f, R * 0.97f); shine.setPosition(cx, cy);
    shine.setFillColor(sf::Color::Transparent);
    shine.setOutlineThickness(std::max(1.0f, ppm * 0.035f));
    shine.setOutlineColor(sf::Color(255, 255, 255, 26));
    (void)rotDeg;
    rt.draw(shine);
}

void drawDriver(Canvas& cv, float hipX, float hipY, float scale, float time, float armTargetX, float armTargetY, bool helmet) {
    const float bob = std::sin(time * 11.0f) * 0.008f * scale;
    const float s = scale;
    const sf::Color outline = cv.dark();
    const sf::Color pants(44, 60, 96);
    const sf::Color skin(246, 202, 160), skinShade(214, 160, 122);
    // Torso (shirt) with overalls bib.
    rrect(cv, hipX - 0.17f * s, hipY + bob, 0.35f * s, 0.46f * s, 0.10f * s, cv.cfg.driverShirt, 1.7f, outline);
    rrect(cv, hipX - 0.10f * s, hipY + bob + 0.01f, 0.21f * s, 0.24f * s, 0.055f * s, pants);
    linePx(cv.rt, cv.P(hipX - 0.08f * s, hipY + bob + 0.24f * s), cv.P(hipX - 0.08f * s, hipY + bob + 0.42f * s), std::max(1.5f, cv.L(0.045f * s)), pants);
    linePx(cv.rt, cv.P(hipX + 0.08f * s, hipY + bob + 0.24f * s), cv.P(hipX + 0.08f * s, hipY + bob + 0.42f * s), std::max(1.5f, cv.L(0.045f * s)), pants);
    // Arm reaching for the steering wheel.
    const float sx = hipX + 0.13f * s, sy = hipY + bob + 0.37f * s;
    const float ex = (sx + armTargetX) * 0.5f + 0.06f * s, ey = (sy + armTargetY) * 0.5f - 0.02f * s;
    capsule(cv, sx, sy, ex, ey, 0.115f * s, cv.cfg.driverShirt, 1.5f, outline);
    capsule(cv, ex, ey, armTargetX, armTargetY, 0.10f * s, cv.cfg.driverShirt, 1.5f, outline);
    disk(cv, armTargetX, armTargetY, 0.070f * s, skin, 1.2f, skinShade);
    // Head, cap/helmet and face.
    const float hx = hipX + 0.015f * s, hy = hipY + bob * 1.6f + 0.61f * s;
    disk(cv, hx, hy, 0.165f * s, skin, 1.7f, outline);
    disk(cv, hx - 0.06f * s, hy - 0.015f * s, 0.035f * s, skinShade);
    disk(cv, hx + 0.085f * s, hy + 0.022f * s, 0.022f * s, sf::Color(34, 34, 44));
    linePx(cv.rt, cv.P(hx + 0.03f * s, hy - 0.07f * s), cv.P(hx + 0.095f * s, hy - 0.055f * s), std::max(1.2f, cv.L(0.028f * s)), sf::Color(110, 66, 54));
    if (helmet) {
        // Cap dome and forward visor.
        poly(cv, {{hx - 0.17f * s, hy + 0.02f * s}, {hx - 0.12f * s, hy + 0.17f * s}, {hx + 0.05f * s, hy + 0.21f * s},
                  {hx + 0.17f * s, hy + 0.10f * s}, {hx + 0.16f * s, hy + 0.02f * s}}, cv.cfg.accent, 1.5f, outline);
        rrect(cv, hx + 0.02f * s, hy + 0.015f * s, 0.25f * s, 0.055f * s, 0.025f * s, cv.cfg.accent, 1.3f, outline);
        linePx(cv.rt, cv.P(hx - 0.13f * s, hy + 0.11f * s), cv.P(hx + 0.07f * s, hy + 0.14f * s), std::max(1.2f, cv.L(0.035f * s)), withAlpha(sf::Color::White, 100));
    } else {
        poly(cv, {{hx - 0.165f * s, hy + 0.02f * s}, {hx - 0.11f * s, hy + 0.16f * s}, {hx + 0.03f * s, hy + 0.20f * s},
                  {hx + 0.13f * s, hy + 0.12f * s}, {hx + 0.16f * s, hy + 0.045f * s}, {hx + 0.04f * s, hy + 0.10f * s}},
             cv.cfg.accent, 1.5f, outline);
        rrect(cv, hx + 0.04f * s, hy + 0.045f * s, 0.16f * s, 0.045f * s, 0.02f * s, cv.cfg.accent, 1.2f, outline);
    }
}

// ---------------------------------------------------------------------------
// Jeep
// ---------------------------------------------------------------------------
void drawJeep(Canvas& cv, float time) {
    const auto& c = cv.cfg;
    const sf::Color out = cv.dark();
    disk(cv, -1.09f, 0.62f, 0.27f, sf::Color(28, 28, 36), 2.0f, out);
    disk(cv, -1.09f, 0.62f, 0.16f, c.rimColor);
    disk(cv, -1.09f, 0.62f, 0.07f, sf::Color(42, 44, 56));
    // Cabin interior and seated driver.
    poly(cv, {{-0.88f, 0.38f}, {0.34f, 0.38f}, {0.14f, 1.14f}, {-0.78f, 1.14f}}, sf::Color(28, 36, 52), 2.0f, out);
    rrect(cv, -0.58f, 0.40f, 0.16f, 0.48f, 0.07f, sf::Color(58, 50, 62));
    drawDriver(cv, c.driverX, c.driverY, 1.0f, time, 0.22f, 0.80f, false);
    // Front windscreen tint + reflection.
    poly(cv, {{0.30f, 0.42f}, {0.15f, 1.11f}, {-0.05f, 1.11f}, {-0.02f, 0.42f}}, withAlpha(sf::Color(130, 214, 246), 112), 0.0f);
    linePx(cv.rt, cv.P(0.15f, 1.02f), cv.P(0.05f, 1.02f), cv.L(0.04f), withAlpha(sf::Color::White, 90));
    // Main body tub and hood.
    rrect(cv, -1.30f, -0.05f, 2.58f, 0.44f, 0.12f, c.primary, 2.2f, out);
    rrect(cv, 0.34f, 0.24f, 0.94f, 0.28f, 0.10f, lighten(c.primary, 0.08f), 2.0f, out);
    for (int i = 0; i < 3; ++i)
        linePx(cv.rt, cv.P(0.62f + i * 0.14f, 0.34f), cv.P(0.70f + i * 0.14f, 0.45f), cv.L(0.035f), withAlpha(out, 155));
    // Rocker step, quarter highlight and racing stripe.
    rrect(cv, -0.82f, -0.13f, 1.55f, 0.11f, 0.045f, c.secondary, 1.8f, out);
    rrect(cv, -1.22f, 0.18f, 0.45f, 0.12f, 0.05f, lighten(c.primary, 0.12f));
    rrect(cv, -0.60f, 0.15f, 1.14f, 0.07f, 0.035f, c.accent);
    linePx(cv.rt, cv.P(0.28f, -0.02f), cv.P(0.30f, 0.24f), cv.L(0.032f), withAlpha(out, 150));
    linePx(cv.rt, cv.P(-0.62f, -0.02f), cv.P(-0.60f, 0.26f), cv.L(0.032f), withAlpha(out, 150));
    rrect(cv, -0.52f, 0.24f, 0.18f, 0.055f, 0.025f, c.secondary, 1.2f, out);
    // Roll cage.
    capsule(cv, 0.30f, 0.38f, 0.14f, 1.15f, 0.09f, c.secondary, 1.7f, out);
    capsule(cv, 0.14f, 1.15f, -0.78f, 1.15f, 0.09f, c.secondary, 1.7f, out);
    capsule(cv, -0.78f, 1.15f, -0.98f, 0.38f, 0.09f, c.secondary, 1.7f, out);
    capsule(cv, -0.36f, 0.38f, -0.40f, 1.14f, 0.075f, c.secondary, 1.4f, out);
    linePx(cv.rt, cv.P(0.13f, 1.185f), cv.P(-0.75f, 1.185f), cv.L(0.025f), withAlpha(lighten(c.secondary, 0.45f), 150));
    // Lamps, bumpers, mirror.
    disk(cv, 1.24f, 0.36f, 0.09f, sf::Color(255, 242, 176), 2.0f, out);
    disk(cv, 1.26f, 0.38f, 0.038f, sf::Color(255, 255, 238));
    disk(cv, -1.26f, 0.34f, 0.07f, sf::Color(236, 68, 60), 1.8f, out);
    rrect(cv, 1.24f, 0.00f, 0.16f, 0.15f, 0.05f, sf::Color(60, 68, 84), 1.8f, out);
    rrect(cv, -1.44f, 0.02f, 0.15f, 0.14f, 0.05f, sf::Color(60, 68, 84), 1.8f, out);
    capsule(cv, 0.30f, 0.46f, 0.38f, 0.54f, 0.035f, c.secondary, 1.0f, out);
    rrect(cv, 0.36f, 0.47f, 0.09f, 0.10f, 0.03f, out);
    rrect(cv, -1.18f, -0.02f, 0.70f, 0.09f, 0.045f, lighten(c.primary, 0.05f));
}

// ---------------------------------------------------------------------------
// Motocross bike + leaning rider
// ---------------------------------------------------------------------------
void drawBike(Canvas& cv, float time) {
    const auto& c = cv.cfg;
    const sf::Color out = cv.dark();
    const sf::Color steel(140, 148, 164), steelDark(78, 84, 98);
    // Swingarm and chain.
    capsule(cv, -0.74f, -0.12f, -0.10f, 0.06f, 0.085f, steelDark, 1.6f, out);
    linePx(cv.rt, cv.P(-0.72f, 0.10f), cv.P(-0.18f, 0.24f), cv.L(0.035f), sf::Color(36, 36, 44));
    // Engine block with cooling fins and skid plate.
    rrect(cv, -0.38f, -0.08f, 0.54f, 0.36f, 0.10f, sf::Color(62, 68, 82), 1.9f, out);
    for (int i = 0; i < 4; ++i) linePx(cv.rt, cv.P(-0.24f, 0.11f + i * 0.055f), cv.P(0.04f, 0.11f + i * 0.055f), cv.L(0.028f), lighten(steelDark, 0.22f));
    disk(cv, -0.12f, 0.04f, 0.12f, steelDark, 1.4f, out);
    disk(cv, -0.12f, 0.04f, 0.055f, c.accent);
    rrect(cv, -0.45f, -0.13f, 0.58f, 0.08f, 0.035f, c.secondary, 1.6f, out);
    // Exhaust pipe and muffler.
    capsule(cv, -0.02f, 0.04f, -0.28f, -0.04f, 0.075f, steel, 1.5f, out);
    capsule(cv, -0.28f, -0.04f, -0.80f, 0.06f, 0.075f, steel, 1.5f, out);
    capsule(cv, -0.78f, 0.05f, -1.12f, 0.12f, 0.13f, lighten(steel, 0.10f), 1.8f, out);
    // Rear fender, frame, forks.
    rrect(cv, -1.20f, 0.24f, 0.68f, 0.10f, 0.05f, c.accent, 1.7f, out);
    capsule(cv, -0.62f, 0.30f, -0.18f, 0.34f, 0.075f, c.secondary, 1.5f, out);
    capsule(cv, -0.22f, 0.32f, 0.36f, 0.66f, 0.09f, c.primary, 1.7f, out);
    capsule(cv, 0.35f, 0.62f, 0.13f, 0.04f, 0.08f, c.secondary, 1.5f, out);
    capsule(cv, 0.36f, 0.78f, 0.76f, -0.12f, 0.09f, steel, 1.7f, out);
    capsule(cv, 0.47f, 0.62f, 0.79f, -0.06f, 0.045f, c.accent);
    // Front fender, number plate, headlight, handlebars.
    rrect(cv, 0.50f, 0.29f, 0.66f, 0.11f, 0.055f, c.primary, 1.8f, out);
    rrect(cv, 0.43f, 0.44f, 0.28f, 0.24f, 0.055f, sf::Color(250, 246, 234), 1.8f, out);
    rrect(cv, 0.50f, 0.52f, 0.16f, 0.07f, 0.025f, c.accent);
    disk(cv, 0.64f, 0.64f, 0.105f, sf::Color(255, 242, 176), 1.9f, out);
    disk(cv, 0.66f, 0.66f, 0.045f, sf::Color(255, 255, 238));
    capsule(cv, 0.30f, 0.82f, 0.54f, 0.88f, 0.055f, steelDark, 1.4f, out);
    capsule(cv, 0.46f, 0.86f, 0.58f, 0.89f, 0.075f, sf::Color(32, 32, 40), 1.2f, out);
    // Seat and sculpted fuel tank.
    poly(cv, {{-0.24f, 0.40f}, {0.22f, 0.42f}, {0.40f, 0.64f}, {0.04f, 0.70f}, {-0.30f, 0.60f}}, c.primary, 2.1f, out);
    poly(cv, {{0.02f, 0.47f}, {0.22f, 0.48f}, {0.34f, 0.62f}, {0.15f, 0.65f}}, lighten(c.primary, 0.2f), 0.0f);
    rrect(cv, -0.66f, 0.48f, 0.56f, 0.11f, 0.055f, sf::Color(38, 36, 46), 1.8f, out);
    // Rider: legs, torso, arms, helmet.
    const sf::Color pants(38, 44, 64), glove(42, 44, 56), skin(246, 202, 160);
    capsule(cv, -0.26f, 0.60f, 0.02f, 0.36f, 0.155f, pants, 1.7f, out);
    capsule(cv, 0.02f, 0.36f, -0.06f, 0.12f, 0.12f, pants, 1.6f, out);
    rrect(cv, -0.16f, 0.05f, 0.32f, 0.13f, 0.055f, sf::Color(42, 38, 46), 1.6f, out);
    capsule(cv, -0.26f, 0.60f, 0.08f, 0.96f, 0.25f, c.driverShirt, 1.8f, out);
    capsule(cv, -0.08f, 0.66f, 0.05f, 0.86f, 0.055f, lighten(c.driverShirt, 0.28f));
    capsule(cv, 0.07f, 0.94f, 0.28f, 0.82f, 0.115f, c.driverShirt, 1.5f, out);
    capsule(cv, 0.28f, 0.82f, 0.50f, 0.88f, 0.085f, skin, 1.4f, out);
    disk(cv, 0.51f, 0.88f, 0.075f, glove, 1.4f, out);
    const float bob = std::sin(time * 12.0f) * 0.012f;
    disk(cv, 0.22f, 1.10f + bob, 0.225f, c.primary, 2.2f, out);
    poly(cv, {{0.17f, 1.27f + bob}, {0.43f, 1.20f + bob}, {0.50f, 1.10f + bob}, {0.30f, 1.03f + bob}, {0.20f, 1.12f + bob}}, lighten(c.primary, 0.2f), 0.0f);
    poly(cv, {{0.31f, 1.16f + bob}, {0.50f, 1.12f + bob}, {0.43f, 1.03f + bob}, {0.20f, 1.05f + bob}}, sf::Color(34, 48, 72), 1.7f, out);
    linePx(cv.rt, cv.P(0.21f, 1.26f + bob), cv.P(0.26f, 1.36f + bob), cv.L(0.045f), c.accent);
    disk(cv, 0.40f, 1.12f + bob, 0.028f, withAlpha(sf::Color::White, 150));
}

// ---------------------------------------------------------------------------
// Monster truck
// ---------------------------------------------------------------------------
void drawMonster(Canvas& cv, float time) {
    const auto& c = cv.cfg;
    const sf::Color out = cv.dark();
    // Exhaust stacks behind the cab.
    for (int i = 0; i < 2; ++i) {
        const float x = -0.58f + i * 0.11f;
        rrect(cv, x, 0.70f, 0.085f, 0.88f, 0.038f, sf::Color(136, 144, 160), 1.6f, out);
        rrect(cv, x - 0.01f, 1.52f, 0.105f, 0.08f, 0.03f, sf::Color(62, 66, 78), 1.4f, out);
        linePx(cv.rt, cv.P(x + 0.025f, 0.80f), cv.P(x + 0.025f, 1.45f), cv.L(0.025f), sf::Color(210, 218, 232));
    }
    // Lower body, rocker, bed, hood.
    rrect(cv, -1.28f, 0.30f, 2.58f, 0.38f, 0.10f, c.primary, 2.3f, out);
    rrect(cv, -1.25f, 0.25f, 2.50f, 0.13f, 0.055f, c.secondary, 1.8f, out);
    rrect(cv, -1.32f, 0.62f, 0.72f, 0.26f, 0.08f, darken(c.primary, 0.88f), 2.1f, out);
    rrect(cv, -1.25f, 0.81f, 0.56f, 0.09f, 0.04f, sf::Color(38, 36, 48), 1.4f, out);
    rrect(cv, 0.28f, 0.62f, 1.08f, 0.30f, 0.10f, lighten(c.primary, 0.07f), 2.1f, out);
    rrect(cv, 0.56f, 0.84f, 0.46f, 0.12f, 0.055f, c.secondary, 1.8f, out);
    rrect(cv, 0.60f, 0.89f, 0.38f, 0.045f, 0.02f, c.accent);
    // Dynamic slashes.
    poly(cv, {{-0.42f, 0.36f}, {-0.16f, 0.36f}, {0.24f, 0.58f}, {-0.02f, 0.58f}}, c.accent, 0.0f);
    poly(cv, {{0.02f, 0.36f}, {0.20f, 0.36f}, {0.58f, 0.58f}, {0.40f, 0.58f}}, c.accent, 0.0f);
    // Cab interior + driver.
    poly(cv, {{-0.50f, 0.60f}, {0.26f, 0.60f}, {0.12f, 1.39f}, {-0.42f, 1.39f}}, sf::Color(28, 32, 48), 2.1f, out);
    rrect(cv, -0.38f, 0.64f, 0.15f, 0.40f, 0.06f, sf::Color(56, 48, 62));
    drawDriver(cv, c.driverX, c.driverY - 0.08f, 0.80f, time, 0.14f, 0.99f, true);
    poly(cv, {{0.23f, 0.64f}, {0.11f, 1.35f}, {0.03f, 1.35f}, {0.02f, 0.64f}}, withAlpha(sf::Color(130, 214, 246), 92), 0.0f);
    // Cab frame and roof.
    capsule(cv, 0.29f, 0.62f, 0.14f, 1.42f, 0.10f, c.primary, 1.8f, out);
    capsule(cv, -0.48f, 0.62f, -0.42f, 1.42f, 0.095f, c.primary, 1.8f, out);
    rrect(cv, -0.55f, 1.38f, 0.82f, 0.15f, 0.07f, lighten(c.primary, 0.06f), 2.1f, out);
    // Roof light bar.
    rrect(cv, -0.46f, 1.52f, 0.66f, 0.08f, 0.04f, c.secondary, 1.6f, out);
    for (int i = 0; i < 4; ++i) {
        disk(cv, -0.36f + i * 0.155f, 1.60f, 0.060f, (i % 2 == 0) ? sf::Color(255, 240, 160) : sf::Color(255, 210, 110), 1.4f, out);
        disk(cv, -0.36f + i * 0.155f, 1.61f, 0.025f, sf::Color(255, 255, 240));
    }
    // Fender flares.
    for (int i = 0; i < 2; ++i) {
        rrect(cv, c.wheelX[i] - 0.52f, 0.36f, 1.04f, 0.16f, 0.08f, c.secondary, 2.0f, out);
        rrect(cv, c.wheelX[i] - 0.40f, 0.46f, 0.80f, 0.055f, 0.025f, lighten(c.secondary, 0.22f));
    }
    // Bumpers and lamps.
    rrect(cv, 1.28f, 0.22f, 0.26f, 0.19f, 0.065f, c.secondary, 2.1f, out);
    rrect(cv, -1.50f, 0.26f, 0.21f, 0.18f, 0.06f, c.secondary, 2.0f, out);
    disk(cv, 1.28f, 0.80f, 0.11f, sf::Color(255, 242, 176), 2.0f, out);
    disk(cv, 1.30f, 0.82f, 0.045f, sf::Color(255, 255, 238));
    disk(cv, -1.28f, 0.78f, 0.08f, sf::Color(236, 68, 60), 1.8f, out);
    rrect(cv, 1.28f, 0.62f, 0.075f, 0.15f, 0.03f, sf::Color(42, 42, 54));
}

// ---------------------------------------------------------------------------
// Sports car
// ---------------------------------------------------------------------------
void drawSports(Canvas& cv, float time) {
    const auto& c = cv.cfg;
    const sf::Color out = cv.dark();
    // Rear wing on two posts.
    capsule(cv, -1.32f, 0.34f, -1.28f, 0.66f, 0.07f, c.secondary, 1.5f, out);
    capsule(cv, -1.10f, 0.34f, -1.08f, 0.66f, 0.07f, c.secondary, 1.5f, out);
    rrect(cv, -1.68f, 0.65f, 0.62f, 0.085f, 0.04f, c.secondary, 2.0f, out);
    rrect(cv, -1.68f, 0.54f, 0.065f, 0.22f, 0.03f, c.accent, 1.5f, out);
    // Lower body and wedge nose.
    rrect(cv, -1.50f, -0.03f, 3.00f, 0.38f, 0.15f, c.primary, 2.3f, out);
    rrect(cv, -1.46f, -0.065f, 2.88f, 0.11f, 0.05f, c.secondary, 1.8f, out);
    poly(cv, {{0.50f, 0.27f}, {1.53f, 0.25f}, {1.48f, 0.40f}, {1.28f, 0.47f}, {0.50f, 0.40f}}, lighten(c.primary, 0.08f), 2.0f, out);
    poly(cv, {{-1.50f, 0.25f}, {-0.86f, 0.25f}, {-0.74f, 0.41f}, {-1.46f, 0.39f}}, c.primary, 2.0f, out);
    // Side intake and racing stripe.
    poly(cv, {{-0.70f, 0.08f}, {-0.24f, 0.08f}, {-0.34f, 0.26f}, {-0.84f, 0.26f}}, sf::Color(30, 34, 46), 1.6f, out);
    linePx(cv.rt, cv.P(-0.28f, 0.15f), cv.P(-0.70f, 0.15f), cv.L(0.035f), c.accent);
    rrect(cv, -0.18f, 0.075f, 1.36f, 0.065f, 0.03f, c.accent);
    linePx(cv.rt, cv.P(0.46f, -0.015f), cv.P(0.50f, 0.27f), cv.L(0.032f), withAlpha(out, 150));
    // Cabin interior.
    poly(cv, {{0.43f, 0.37f}, {0.07f, 0.72f}, {-0.52f, 0.74f}, {-0.86f, 0.37f}}, sf::Color(24, 30, 46), 2.0f, out);
    rrect(cv, -0.44f, 0.39f, 0.14f, 0.28f, 0.055f, sf::Color(58, 50, 64));
    drawDriver(cv, c.driverX - 0.02f, 0.27f, 0.68f, time, 0.19f, 0.52f, true);
    // Glass tint + reflection.
    poly(cv, {{0.38f, 0.39f}, {0.06f, 0.74f}, {-0.50f, 0.76f}, {-0.82f, 0.39f}}, withAlpha(sf::Color(122, 206, 242), 72), 0.0f);
    linePx(cv.rt, cv.P(0.27f, 0.59f), cv.P(-0.04f, 0.70f), cv.L(0.045f), withAlpha(sf::Color::White, 86));
    // Roof frame and mirror.
    capsule(cv, 0.45f, 0.38f, 0.08f, 0.78f, 0.085f, c.primary, 1.8f, out);
    capsule(cv, 0.08f, 0.78f, -0.55f, 0.80f, 0.085f, c.primary, 1.8f, out);
    capsule(cv, -0.55f, 0.80f, -0.90f, 0.38f, 0.085f, c.primary, 1.8f, out);
    capsule(cv, 0.36f, 0.48f, 0.46f, 0.52f, 0.035f, c.secondary, 1.0f, out);
    rrect(cv, 0.44f, 0.46f, 0.10f, 0.085f, 0.03f, c.secondary, 1.2f, out);
    // Lamps and splitter.
    rrect(cv, 1.24f, 0.27f, 0.23f, 0.10f, 0.04f, sf::Color(255, 244, 190), 1.8f, out);
    rrect(cv, 1.32f, 0.295f, 0.11f, 0.045f, 0.02f, sf::Color(255, 255, 242));
    rrect(cv, -1.51f, 0.25f, 0.13f, 0.08f, 0.035f, sf::Color(236, 68, 60), 1.7f, out);
    rrect(cv, 1.40f, -0.055f, 0.20f, 0.075f, 0.03f, c.secondary, 1.8f, out);
    rrect(cv, -1.46f, -0.055f, 0.20f, 0.065f, 0.03f, c.secondary, 1.7f, out);
    disk(cv, -1.34f, 0.07f, 0.065f, sf::Color(78, 82, 96), 1.5f, out);
    disk(cv, -1.20f, 0.07f, 0.060f, sf::Color(92, 96, 110), 1.5f, out);
}

// ---------------------------------------------------------------------------
// Tractor
// ---------------------------------------------------------------------------
void drawTractor(Canvas& cv, float time) {
    const auto& c = cv.cfg;
    const sf::Color out = cv.dark();
    const sf::Color steel(138, 146, 162);
    // Rear mudguard and flap.
    rrect(cv, c.wheelX[0] - 0.58f, 0.48f, 1.16f, 0.16f, 0.08f, c.primary, 2.2f, out);
    capsule(cv, c.wheelX[0] - 0.56f, 0.50f, c.wheelX[0] - 0.60f, 0.20f, 0.09f, c.secondary, 1.6f, out);
    // Chassis, engine hood and grille.
    rrect(cv, -0.96f, 0.22f, 1.98f, 0.32f, 0.08f, c.secondary, 2.0f, out);
    rrect(cv, -0.08f, 0.42f, 1.22f, 0.36f, 0.12f, c.primary, 2.2f, out);
    rrect(cv, 0.02f, 0.55f, 0.86f, 0.075f, 0.035f, c.secondary);
    rrect(cv, 1.03f, 0.44f, 0.16f, 0.31f, 0.055f, sf::Color(38, 42, 50), 1.8f, out);
    for (int i = 0; i < 3; ++i) linePx(cv.rt, cv.P(1.075f + i * 0.038f, 0.48f), cv.P(1.075f + i * 0.038f, 0.71f), cv.L(0.022f), steel);
    rrect(cv, 1.16f, 0.27f, 0.19f, 0.14f, 0.05f, sf::Color(54, 58, 68), 1.9f, out);
    // Exhaust stack.
    rrect(cv, 0.72f, 0.76f, 0.09f, 0.60f, 0.04f, steel, 1.6f, out);
    rrect(cv, 0.69f, 1.32f, 0.15f, 0.075f, 0.03f, sf::Color(58, 62, 72), 1.4f, out);
    linePx(cv.rt, cv.P(0.75f, 0.84f), cv.P(0.75f, 1.26f), cv.L(0.025f), sf::Color(212, 220, 232));
    // Front fender and lamps.
    rrect(cv, c.wheelX[1] - 0.46f, 0.15f, 0.90f, 0.11f, 0.055f, c.primary, 2.0f, out);
    disk(cv, 1.10f, 0.80f, 0.085f, sf::Color(255, 242, 176), 1.9f, out);
    disk(cv, 1.12f, 0.82f, 0.036f, sf::Color(255, 255, 238));
    // Cab floor and seat.
    rrect(cv, -0.98f, 0.46f, 1.02f, 0.12f, 0.05f, c.primary, 2.0f, out);
    rrect(cv, -0.56f, 0.56f, 0.36f, 0.13f, 0.055f, sf::Color(56, 48, 60), 1.6f, out);
    rrect(cv, -0.66f, 0.56f, 0.13f, 0.48f, 0.055f, sf::Color(56, 48, 60), 1.6f, out);
    // Driver.
    drawDriver(cv, c.driverX, c.driverY - 0.06f, 0.86f, time, 0.20f, 0.98f, true);
    // Steering column and wheel.
    capsule(cv, 0.40f, 0.64f, 0.20f, 0.94f, 0.055f, steel, 1.3f, out);
    capsule(cv, 0.08f, 0.97f, 0.30f, 1.02f, 0.06f, sf::Color(36, 36, 44), 1.3f, out);
    // Cab roll posts and glass.
    poly(cv, {{0.30f, 0.72f}, {0.20f, 1.44f}, {0.02f, 1.44f}, {0.00f, 0.72f}}, withAlpha(sf::Color(130, 214, 246), 62), 0.0f);
    capsule(cv, -0.86f, 0.56f, -0.82f, 1.48f, 0.085f, c.secondary, 1.7f, out);
    capsule(cv, 0.32f, 0.66f, 0.18f, 1.48f, 0.085f, c.secondary, 1.7f, out);
    linePx(cv.rt, cv.P(0.25f, 1.35f), cv.P(0.19f, 0.85f), cv.L(0.04f), withAlpha(sf::Color::White, 76));
    // Canopy roof and amber beacon.
    rrect(cv, -0.94f, 1.44f, 1.27f, 0.18f, 0.08f, c.primary, 2.2f, out);
    rrect(cv, -0.90f, 1.45f, 1.18f, 0.055f, 0.025f, c.secondary);
    disk(cv, -0.54f, 1.65f, 0.085f, sf::Color(255, 168, 48), 1.8f, out);
    disk(cv, -0.56f, 1.67f, 0.035f, sf::Color(255, 238, 170));
    // Mudguard bolt accents.
    for (int i = 0; i < 3; ++i) disk(cv, c.wheelX[0] - 0.36f + i * 0.32f, 0.56f, 0.035f, lighten(c.primary, 0.32f));
}

// ---------------------------------------------------------------------------
// Tank (hull, turret and commander; treads are overlaid after the wheels)
// ---------------------------------------------------------------------------
void drawTank(Canvas& cv, float time) {
    const auto& c = cv.cfg;
    const sf::Color out = cv.dark();
    const sf::Color steel(134, 142, 156), steelHi(188, 196, 208), steelDark(74, 80, 94);
    // Rear exhaust grille.
    rrect(cv, -1.56f, 0.02f, 0.22f, 0.34f, 0.05f, steelDark, 1.8f, out);
    for (int i = 0; i < 3; ++i) linePx(cv.rt, cv.P(-1.53f, 0.10f + i * 0.08f), cv.P(-1.37f, 0.10f + i * 0.08f), cv.L(0.03f), steel);
    // Main hull and sloped front armour.
    rrect(cv, -1.44f, -0.08f, 2.86f, 0.46f, 0.10f, c.primary, 2.3f, out);
    poly(cv, {{1.36f, -0.06f}, {1.68f, 0.14f}, {1.56f, 0.38f}, {1.06f, 0.38f}, {1.36f, 0.10f}}, lighten(c.primary, 0.10f), 2.2f, out);
    // Top deck highlight and side skirts.
    rrect(cv, -1.24f, 0.30f, 2.36f, 0.085f, 0.04f, lighten(c.primary, 0.16f));
    rrect(cv, -1.62f, -0.17f, 3.22f, 0.15f, 0.055f, c.secondary, 2.1f, out);
    for (int i = 0; i < 7; ++i) disk(cv, -1.42f + i * 0.47f, -0.095f, 0.035f, lighten(c.secondary, 0.30f));
    // Emblem, tow hooks and headlight.
    disk(cv, -1.02f, 0.13f, 0.115f, c.accent, 1.6f, out);
    disk(cv, -1.02f, 0.13f, 0.055f, c.primary);
    rrect(cv, -1.20f, 0.05f, 0.36f, 0.16f, 0.05f, darken(c.primary, 0.86f), 1.4f, out);
    rrect(cv, 1.40f, 0.02f, 0.20f, 0.16f, 0.05f, steelDark, 1.8f, out);
    disk(cv, 1.55f, 0.25f, 0.070f, sf::Color(255, 242, 176), 1.8f, out);
    disk(cv, 1.57f, 0.26f, 0.030f, sf::Color(255, 255, 238));
    // Turret body with cast highlight.
    rrect(cv, -0.70f, 0.38f, 1.42f, 0.44f, 0.20f, lighten(c.primary, 0.04f), 2.3f, out);
    rrect(cv, -0.52f, 0.68f, 0.92f, 0.075f, 0.035f, lighten(c.primary, 0.20f));
    capsule(cv, 0.46f, 0.50f, 0.68f, 0.50f, 0.05f, darken(c.primary, 0.86f));
    // Antenna.
    linePx(cv.rt, cv.P(-0.58f, 0.80f), cv.P(-0.70f, 1.42f), std::max(1.5f, cv.L(0.03f)), steelDark);
    disk(cv, -0.70f, 1.43f, 0.045f, c.accent, 1.2f, out);
    // Commander hatch ring, then the commander emerging from it.
    ellipseLocal(cv, c.driverX, 0.80f, 0.27f, 0.085f, c.secondary);
    drawDriver(cv, c.driverX, 0.50f, 0.70f, time, 0.26f, 0.92f, true);
    // Hatch front lip and turret stowage box.
    poly(cv, {{-0.44f, 0.78f}, {0.06f, 0.78f}, {0.02f, 0.86f}, {-0.40f, 0.86f}}, c.secondary, 1.6f, out);
    rrect(cv, -0.62f, 0.40f, 0.26f, 0.18f, 0.05f, c.secondary, 1.6f, out);
    // Main gun: mantlet, barrel and muzzle brake.
    disk(cv, 0.70f, 0.62f, 0.135f, c.secondary, 1.9f, out);
    capsule(cv, 0.74f, 0.62f, 1.88f, 0.70f, 0.115f, steel, 1.9f, out);
    linePx(cv.rt, cv.P(0.82f, 0.655f), cv.P(1.80f, 0.725f), cv.L(0.035f), steelHi);
    rrect(cv, 1.80f, 0.60f, 0.22f, 0.18f, 0.05f, c.secondary, 1.8f, out);
    rrect(cv, 1.93f, 0.635f, 0.09f, 0.11f, 0.03f, steelDark, 1.2f, out);
}

// Animated track band drawn after the wheels so the tank appears to run on treads.
void drawTankTreads(Canvas& cv, float time) {
    const auto& c = cv.cfg;
    const sf::Color out = cv.dark();
    const float x0 = c.wheelX[0] - c.wheelRadius[0] - 0.085f;
    const float x1 = c.wheelX[1] + c.wheelRadius[1] + 0.085f;
    const float top = c.wheelY[0] + c.wheelRadius[0] + 0.09f;
    const float bot = c.wheelY[0] - c.wheelRadius[0] - 0.09f;
    // Outer belt.
    rrect(cv, x0, bot, x1 - x0, top - bot, 0.44f, sf::Color(34, 36, 42), 2.3f, out);
    // Inner belt rim.
    rrect(cv, x0 + 0.075f, bot + 0.075f, x1 - x0 - 0.15f, top - bot - 0.15f, 0.37f, sf::Color(58, 62, 70));
    // Tread plates sliding along the loop (animated so they creep with time).
    const float travel = std::fmod(time * 0.45f, 1.0f);
    const int plates = 13;
    for (int i = 0; i < plates; ++i) {
        const float t = (static_cast<float>(i) + travel) / static_cast<float>(plates);
        const float x = x0 + 0.34f + t * (x1 - x0 - 0.68f);
        rrect(cv, x - 0.065f, bot + 0.012f, 0.13f, 0.06f, 0.02f, sf::Color(96, 100, 110));
        rrect(cv, x - 0.065f, top - 0.072f, 0.13f, 0.06f, 0.02f, sf::Color(84, 88, 98));
    }
    // Road wheels peeking through the belt.
    for (int i = 0; i < 3; ++i) {
        const float wx = -0.62f + i * 0.62f;
        disk(cv, wx, -0.50f, 0.17f, sf::Color(40, 42, 50), 1.6f, out);
        disk(cv, wx, -0.50f, 0.105f, sf::Color(118, 124, 138));
        disk(cv, wx, -0.50f, 0.045f, sf::Color(46, 48, 58));
    }
    // Drive sprockets at both ends.
    for (int i = 0; i < 2; ++i) {
        const float sx = i == 0 ? x0 + 0.42f : x1 - 0.42f;
        disk(cv, sx, c.wheelY[i], 0.30f, sf::Color(62, 66, 76), 2.0f, out);
        disk(cv, sx, c.wheelY[i], 0.20f, c.rimColor);
        disk(cv, sx, c.wheelY[i], 0.085f, sf::Color(44, 46, 56));
        for (int k = 0; k < 5; ++k) {
            const float a = time * 1.4f + k * TAU / 5.0f;
            linePx(cv.rt, cv.P(sx, c.wheelY[i]), cv.P(sx + std::cos(a) * 0.18f, c.wheelY[i] + std::sin(a) * 0.18f), std::max(1.5f, cv.L(0.045f)), sf::Color(52, 54, 66));
        }
    }
}

// ---------------------------------------------------------------------------
// Racing / stadium truck
// ---------------------------------------------------------------------------
void drawTruck(Canvas& cv, float time) {
    const auto& c = cv.cfg;
    const sf::Color out = cv.dark();
    const sf::Color steel(138, 146, 162);
    // Chassis rail shadow under the body.
    rrect(cv, -1.46f, -0.26f, 2.92f, 0.20f, 0.07f, c.secondary, 2.0f, out);
    // Main body.
    rrect(cv, -1.58f, -0.08f, 3.16f, 0.46f, 0.13f, c.primary, 2.3f, out);
    rrect(cv, -1.52f, -0.05f, 2.98f, 0.09f, 0.045f, c.accent);
    // Rear bed with tonneau and roll bar.
    rrect(cv, -1.52f, 0.34f, 1.10f, 0.30f, 0.09f, lighten(c.primary, 0.08f), 2.1f, out);
    rrect(cv, -1.40f, 0.57f, 0.86f, 0.07f, 0.035f, c.secondary, 1.5f, out);
    capsule(cv, -1.34f, 0.55f, -1.20f, 0.98f, 0.075f, c.secondary, 1.6f, out);
    capsule(cv, -0.76f, 0.55f, -0.88f, 0.98f, 0.075f, c.secondary, 1.6f, out);
    rrect(cv, -1.56f, 0.95f, 0.98f, 0.09f, 0.04f, c.secondary, 2.0f, out);
    rrect(cv, -1.57f, 0.84f, 0.07f, 0.25f, 0.03f, c.accent, 1.5f, out);
    rrect(cv, -0.64f, 0.84f, 0.07f, 0.25f, 0.03f, c.accent, 1.5f, out);
    // Side number roundel and accent slashes.
    disk(cv, -1.02f, 0.42f, 0.13f, sf::Color(250, 246, 234), 1.7f, out);
    disk(cv, -1.02f, 0.42f, 0.065f, c.accent);
    poly(cv, {{-0.40f, -0.055f}, {-0.16f, -0.055f}, {0.10f, 0.37f}, {-0.14f, 0.37f}}, c.accent, 0.0f);
    poly(cv, {{-0.10f, -0.055f}, {0.02f, -0.055f}, {0.28f, 0.37f}, {0.16f, 0.37f}}, c.accent, 0.0f);
    // Cab interior + driver.
    poly(cv, {{-0.44f, 0.38f}, {0.40f, 0.38f}, {0.25f, 1.16f}, {-0.34f, 1.16f}}, sf::Color(26, 32, 48), 2.1f, out);
    rrect(cv, -0.34f, 0.42f, 0.15f, 0.42f, 0.06f, sf::Color(56, 48, 62));
    drawDriver(cv, c.driverX, c.driverY - 0.09f, 0.86f, time, 0.21f, 0.88f, true);
    // Windscreen and reflection.
    poly(cv, {{0.37f, 0.42f}, {0.24f, 1.14f}, {0.13f, 1.14f}, {0.11f, 0.42f}}, withAlpha(sf::Color(130, 214, 246), 92), 0.0f);
    linePx(cv.rt, cv.P(0.27f, 1.03f), cv.P(0.21f, 0.56f), cv.L(0.045f), withAlpha(sf::Color::White, 88));
    // Cab frame and roof.
    capsule(cv, 0.42f, 0.38f, 0.28f, 1.20f, 0.095f, c.primary, 1.8f, out);
    capsule(cv, -0.46f, 0.38f, -0.36f, 1.20f, 0.095f, c.primary, 1.8f, out);
    rrect(cv, -0.42f, 1.17f, 0.76f, 0.15f, 0.07f, lighten(c.primary, 0.08f), 2.1f, out);
    // Roof light bar.
    rrect(cv, -0.34f, 1.31f, 0.60f, 0.075f, 0.035f, c.secondary, 1.5f, out);
    for (int i = 0; i < 4; ++i) {
        disk(cv, -0.25f + i * 0.14f, 1.39f, 0.055f, sf::Color(255, 240, 160), 1.3f, out);
        disk(cv, -0.25f + i * 0.14f, 1.40f, 0.022f, sf::Color(255, 255, 240));
    }
    // Hood, scoop and lamp pods.
    rrect(cv, 0.38f, 0.30f, 1.22f, 0.30f, 0.10f, lighten(c.primary, 0.06f), 2.1f, out);
    poly(cv, {{0.74f, 0.30f}, {0.94f, 0.30f}, {0.86f, 0.60f}, {0.66f, 0.60f}}, c.accent, 0.0f);
    poly(cv, {{1.04f, 0.30f}, {1.16f, 0.30f}, {1.08f, 0.60f}, {0.96f, 0.60f}}, c.accent, 0.0f);
    rrect(cv, 0.52f, 0.50f, 0.30f, 0.13f, 0.05f, c.secondary, 1.7f, out);
    rrect(cv, 0.555f, 0.535f, 0.11f, 0.065f, 0.025f, sf::Color(24, 24, 32));
    // Fender flares.
    for (int i = 0; i < 2; ++i) {
        rrect(cv, c.wheelX[i] - 0.54f, 0.24f, 1.08f, 0.15f, 0.07f, c.secondary, 2.0f, out);
        rrect(cv, c.wheelX[i] - 0.40f, 0.335f, 0.80f, 0.045f, 0.02f, lighten(c.secondary, 0.25f));
    }
    // Bumpers and lamps.
    rrect(cv, 1.55f, 0.02f, 0.20f, 0.27f, 0.06f, c.secondary, 2.0f, out);
    rrect(cv, -1.73f, 0.08f, 0.18f, 0.24f, 0.06f, c.secondary, 2.0f, out);
    rrect(cv, 1.48f, 0.38f, 0.14f, 0.15f, 0.05f, sf::Color(255, 242, 176), 1.9f, out);
    rrect(cv, 1.51f, 0.42f, 0.07f, 0.07f, 0.025f, sf::Color(255, 255, 240));
    rrect(cv, -1.61f, 0.38f, 0.08f, 0.13f, 0.035f, sf::Color(236, 68, 60), 1.7f, out);
}

} // namespace

void drawVehicleBody(Canvas& cv, float time) {
    switch (cv.cfg.id) {
    case VEH_Jeep: drawJeep(cv, time); break;
    case VEH_Bike: drawBike(cv, time); break;
    case VEH_Monster: drawMonster(cv, time); break;
    case VEH_Sports: drawSports(cv, time); break;
    case VEH_Tractor: drawTractor(cv, time); break;
    case VEH_Tank: drawTank(cv, time); break;
    case VEH_Truck: drawTruck(cv, time); break;
    default: drawJeep(cv, time); break;
    }
}

// ---------------------------------------------------------------------------
// World-space drawing (gameplay): chassis body + physics wheels.
// ---------------------------------------------------------------------------
void VehicleArt::draw(sf::RenderTarget& rt, const Camera& cam, const Vehicle& vehicle, float time) {
    if (!vehicle.isCreated()) return;
    const VehicleConfig& cfg = vehicle.config();
    const b2Vec2 pos = vehicle.position();
    const float ppm = cam.scale(); // screen pixels per metre
    const Vec2 bodyScreen = cam.worldToScreen({pos.x, pos.y});
    // Tiny idle rumble when the engine is running.
    const float rumble = std::sin(time * 34.0f) * 0.006f * vehicle.engineLoad();
    Canvas cv(rt, cfg, sf::Vector2f(bodyScreen.x, bodyScreen.y + rumble * ppm), ppm, vehicle.angle());
    drawVehicleBody(cv, time);
    if (cfg.id == VEH_Tank) {
        drawTankTreads(cv, time);
        return;
    }
    const sf::Color tire(44, 44, 52);
    for (int i = 0; i < 2; ++i) {
        const b2Vec2 wp = vehicle.wheelPosition(i);
        const Vec2 sp = cam.worldToScreen({wp.x, wp.y});
        wheelAt(rt, sp.x, sp.y, cfg.wheelRadius[i] * ppm, vehicle.wheelAngle(i), cfg.rimColor, tire, ppm);
        // Soft rim highlight so the wheel pops against dark terrain.
        sf::CircleShape glint(cfg.wheelRadius[i] * ppm * 0.5f, 20);
        glint.setOrigin(cfg.wheelRadius[i] * ppm * 0.5f, cfg.wheelRadius[i] * ppm * 0.5f);
        glint.setPosition(static_cast<float>(sp.x) - cfg.wheelRadius[i] * ppm * 0.22f, static_cast<float>(sp.y) - cfg.wheelRadius[i] * ppm * 0.24f);
        glint.setFillColor(sf::Color(255, 255, 255, 12));
        rt.draw(glint);
    }
}

// ---------------------------------------------------------------------------
// Menu / garage preview (static wheels at their rest anchor positions).
// ---------------------------------------------------------------------------
void VehicleArt::drawPreview(sf::RenderTarget& rt, const VehicleConfig& cfg, sf::Vector2f bodyScreenPos,
                             float pixelsPerMetre, float wheelSpinRad, float time) {
    Canvas cv(rt, cfg, bodyScreenPos, pixelsPerMetre, 0.0f);
    drawVehicleBody(cv, time);
    if (cfg.id == VEH_Tank) {
        drawTankTreads(cv, time);
        return;
    }
    const sf::Color tire(44, 44, 52);
    for (int i = 0; i < 2; ++i) {
        const sf::Vector2f wp = cv.P(cfg.wheelX[i], cfg.wheelY[i]);
        wheelAt(rt, wp.x, wp.y, cfg.wheelRadius[i] * pixelsPerMetre, wheelSpinRad, cfg.rimColor, tire, pixelsPerMetre);
    }
}

} // namespace hca
