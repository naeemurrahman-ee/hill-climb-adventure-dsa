#include "Background.h"

#include <cmath>
#include <vector>

namespace hca {

namespace {
const float kStep = 18.0f;
inline sf::Color mixc(sf::Color a, sf::Color b, float t) { return lerpColor(a, b, t); }

void glowCircle(sf::RenderTarget& rt, float cx, float cy, float r, sf::Color color, int alpha) {
    sf::CircleShape c(r, 48);
    c.setOrigin(r, r);
    c.setPosition(cx, cy);
    c.setFillColor(withAlpha(color, alpha));
    rt.draw(c);
}

void softGlow(sf::RenderTarget& rt, float cx, float cy, float radius, sf::Color color, int strength) {
    // Additive concentric halos give a smooth glow without shaders.
    sf::RenderStates add;
    add.blendMode = sf::BlendAdd;
    const int rings = 6;
    for (int i = 0; i < rings; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(rings);
        const float r = radius * (1.0f - t * 0.82f);
        const int a = static_cast<int>(strength * (0.10f + 0.24f * t * t));
        sf::CircleShape c(r, 48);
        c.setOrigin(r, r);
        c.setPosition(cx, cy);
        c.setFillColor(withAlpha(color, a));
        rt.draw(c, add);
    }
}
} // namespace

void Background::reset(const EnvironmentConfig& env, uint32_t layoutSeed) {
    env_ = &env;
    seed_ = layoutSeed ^ env.seed;
    camX_ = camY_ = 0.0f;
    stars_.clear();
    clouds_.clear();
    mesas_.clear();
    motes_.clear();
    shootLife_ = 0.0f;
    shootTimer_ = 3.5f;

    Rng rng(seed_ ^ 0xA53D1D27u);

    // ---- Weather selection -------------------------------------------------
    if (env.snowfall) weather_ = Weather::Snow;
    else if (env.leaves) weather_ = Weather::Leaves;
    else if (env.embers) weather_ = Weather::Embers;
    else if (env.planet) weather_ = Weather::Motes;
    else if (env.mesas) weather_ = Weather::Dust;
    else weather_ = Weather::Pollen;

    // ---- Stars -------------------------------------------------------------
    if (env.stars) {
        const int count = 150;
        for (int i = 0; i < count; ++i) {
            Star s;
            s.x = rng.range(0.0f, VIRTUAL_W);
            s.y = rng.range(6.0f, 470.0f);
            const float t = rng.unit();
            s.size = 0.7f + t * t * 2.6f;
            s.phase = rng.range(0.0f, TAU);
            s.speed = rng.range(0.8f, 2.8f);
            s.tint = rng.chance(0.25f) ? sf::Color(190, 214, 255) : (rng.chance(0.3f) ? sf::Color(255, 236, 206) : sf::Color(245, 248, 255));
            stars_.push_back(s);
        }
    }

    // ---- Clouds ------------------------------------------------------------
    const bool cloudless = env.planet || env.lava;
    if (!cloudless) {
        const int farCount = 5, nearCount = 4;
        for (int i = 0; i < farCount; ++i) {
            Cloud c;
            c.x = rng.range(0.0f, VIRTUAL_W + 200.0f);
            c.y = rng.range(64.0f, 190.0f);
            c.scale = rng.range(0.55f, 0.95f);
            c.speed = rng.range(3.0f, 7.5f);
            c.alpha = env.mesas ? 42 : 78;
            c.layer = 0;
            clouds_.push_back(c);
        }
        for (int i = 0; i < nearCount; ++i) {
            Cloud c;
            c.x = rng.range(0.0f, VIRTUAL_W + 320.0f);
            c.y = rng.range(112.0f, 250.0f);
            c.scale = rng.range(1.05f, 1.75f);
            c.speed = rng.range(8.0f, 16.0f);
            c.alpha = env.mesas ? 56 : 128;
            c.layer = 1;
            clouds_.push_back(c);
        }
    }

    // ---- Weather motes -----------------------------------------------------
    auto addMote = [&](float x, float y, float vx, float vy, float size, int kind, sf::Color color, float spin) {
        Mote m;
        m.x = x; m.y = y; m.vx = vx; m.vy = vy; m.size = size; m.kind = kind; m.color = color;
        m.phase = rng.range(0.0f, TAU); m.spin = spin;
        motes_.push_back(m);
    };
    switch (weather_) {
    case Weather::Snow: {
        for (int i = 0; i < 160; ++i) {
            const float size = rng.range(1.1f, 4.2f);
            const int a = static_cast<int>(120 + size * 24.0f);
            addMote(rng.range(0.0f, VIRTUAL_W), rng.range(0.0f, VIRTUAL_H), rng.range(-22.0f, 14.0f), rng.range(26.0f, 78.0f),
                    size, 0, sf::Color(255, 255, 255, std::min(a, 238)), 0.0f);
        }
        break;
    }
    case Weather::Leaves: {
        const sf::Color cols[] = {sf::Color(255, 196, 74), sf::Color(244, 138, 66), sf::Color(170, 214, 96), sf::Color(126, 188, 92), sf::Color(232, 102, 78)};
        for (int i = 0; i < 36; ++i) {
            addMote(rng.range(0.0f, VIRTUAL_W), rng.range(0.0f, VIRTUAL_H), rng.range(-24.0f, 26.0f), rng.range(22.0f, 54.0f),
                    rng.range(4.2f, 8.4f), 1, cols[rng.rangeInt(0, 4)], rng.range(1.6f, 4.2f));
        }
        break;
    }
    case Weather::Embers: {
        const sf::Color cols[] = {sf::Color(255, 148, 52), sf::Color(255, 96, 42), sf::Color(255, 208, 96), sf::Color(255, 122, 62)};
        for (int i = 0; i < 92; ++i) {
            addMote(rng.range(0.0f, VIRTUAL_W), rng.range(0.0f, VIRTUAL_H), rng.range(-16.0f, 28.0f), rng.range(-92.0f, -26.0f),
                    rng.range(0.9f, 3.0f), 2, cols[rng.rangeInt(0, 3)], 0.0f);
        }
        for (int i = 0; i < 40; ++i) {
            addMote(rng.range(0.0f, VIRTUAL_W), rng.range(0.0f, VIRTUAL_H), rng.range(-18.0f, 18.0f), rng.range(14.0f, 42.0f),
                    rng.range(1.2f, 2.6f), 4, sf::Color(46, 38, 44, 120), 0.0f);
        }
        break;
    }
    case Weather::Motes: {
        for (int i = 0; i < 70; ++i) {
            addMote(rng.range(0.0f, VIRTUAL_W), rng.range(0.0f, VIRTUAL_H), rng.range(-10.0f, 10.0f), rng.range(-8.0f, 8.0f),
                    rng.range(0.8f, 2.3f), 2, sf::Color(206, 214, 240, static_cast<int>(rng.range(64.0f, 150.0f))), 0.0f);
        }
        break;
    }
    case Weather::Dust: {
        for (int i = 0; i < 60; ++i) {
            addMote(rng.range(-40.0f, VIRTUAL_W), rng.range(240.0f, VIRTUAL_H), rng.range(-240.0f, -90.0f), rng.range(-10.0f, 10.0f),
                    rng.range(2.0f, 5.2f), 3, sf::Color(250, 222, 170, static_cast<int>(rng.range(22.0f, 54.0f))), 0.0f);
        }
        break;
    }
    case Weather::Pollen:
    default: {
        for (int i = 0; i < 48; ++i) {
            addMote(rng.range(0.0f, VIRTUAL_W), rng.range(60.0f, VIRTUAL_H), rng.range(-18.0f, 18.0f), rng.range(-10.0f, 8.0f),
                    rng.range(1.2f, 2.9f), 0, sf::Color(255, 252, 220, static_cast<int>(rng.range(86.0f, 170.0f))), 0.0f);
        }
        break;
    }
    }

    // ---- Mesas (desert) ----------------------------------------------------
    if (env.mesas) {
        for (int i = 0; i < 9; ++i) {
            Mesa m;
            m.x = 160.0f + i * 290.0f + rng.range(-60.0f, 60.0f);
            m.width = rng.range(150.0f, 310.0f);
            m.height = rng.range(86.0f, 196.0f);
            m.baseY = 592.0f;
            m.colorMix = rng.range(0.0f, 1.0f);
            mesas_.push_back(m);
        }
    }
}

void Background::update(float dt, float cameraX, float cameraY) {
    camX_ = cameraX;
    camY_ = cameraY;
    const float wind = (weather_ == Weather::Dust) ? -1.6f : 1.0f;
    for (std::size_t i = 0; i < motes_.size(); ++i) {
        Mote& m = motes_[i];
        const float extra = (m.kind == 1 || m.kind == 0) ? std::sin(cameraX * 0.7f + m.phase) * 8.0f : 0.0f;
        m.x += (m.vx * wind + extra) * dt;
        m.y += m.vy * dt;
        if (m.kind == 2 || m.kind == 4) { // embers & ash drift with a gentle flutter
            m.x += std::sin(m.y * 0.02f + m.phase) * 14.0f * dt;
        }
        if (m.x < -40.0f) m.x += VIRTUAL_W + 80.0f;
        if (m.x > VIRTUAL_W + 40.0f) m.x -= VIRTUAL_W + 80.0f;
        if (m.y < -40.0f) m.y += VIRTUAL_H + 80.0f;
        if (m.y > VIRTUAL_H + 40.0f) m.y -= VIRTUAL_H + 80.0f;
    }
    for (std::size_t i = 0; i < clouds_.size(); ++i) {
        Cloud& c = clouds_[i];
        c.x += c.speed * dt;
        if (c.x > VIRTUAL_W + 360.0f) c.x = -360.0f;
    }
    if (env_->stars) {
        if (shootLife_ > 0.0f) {
            shootLife_ -= dt;
            shootX_ -= 330.0f * dt;
            shootY_ += 190.0f * dt;
        } else {
            shootTimer_ -= dt;
            if (shootTimer_ <= 0.0f) {
                shootTimer_ = 4.0f + hash01(seed_ + static_cast<uint32_t>(camX_ * 13.0f)) * 5.0f;
                shootLife_ = 0.62f;
                shootX_ = 760.0f + hash01(seed_ + 7u) * 420.0f;
                shootY_ = 40.0f + hash01(seed_ + 11u) * 150.0f;
            }
        }
    }
}

float Background::ridgeHeight(int layer, float u, RidgeStyle style, float amplitude, float freq) const {
    const uint32_t s = seed_ + 131U * static_cast<uint32_t>(layer + 1);
    const float lf = static_cast<float>(layer + 1);
    const float v = fbm1(u * freq, s, 3); // ~[-0.55, 0.55]
    float h = 0.6f;
    switch (style) {
    case RidgeStyle::Rolling:
        h = 0.64f + 0.52f * v + 0.20f * std::sin(u * freq * 2.1f + lf * 1.9f);
        break;
    case RidgeStyle::Peaks: {
        const float n = valueNoise1(u * freq * 1.35f, s) * 0.62f + fbm1(u * freq * 2.7f, s + 17U, 2) * 0.42f;
        const float ridge = 1.0f - std::fabs(n);
        h = std::pow(clampf(ridge, 0.0f, 1.0f), 1.55f) + 0.08f * std::sin(u * freq * 4.3f + lf);
        break;
    }
    case RidgeStyle::Dunes:
        h = 0.56f + 0.34f * std::sin(u * freq * 1.55f + lf * 1.3f + 1.8f * std::sin(u * freq * 0.39f + lf)) + 0.16f * v;
        break;
    case RidgeStyle::Craters: {
        h = 0.60f + 0.55f * v + 0.14f * std::sin(u * freq * 2.6f + 0.6f);
        const float c = frac01(u * freq * 0.56f + lf * 0.37f);
        const float d = std::fabs(c - 0.5f) * 2.0f;
        if (d < 0.36f) { const float k = 1.0f - d / 0.36f; h -= k * k * 0.62f; }
        break;
    }
    case RidgeStyle::Mesas:
    default:
        h = 0.5f + 0.5f * std::sin(u * freq * 1.4f + lf);
        break;
    }
    return std::max(0.0f, h) * amplitude;
}

void Background::drawSky(sf::RenderTarget& rt) const {
    struct Stop { float y; sf::Color c; };
    const sf::Color deep = shade(env_->skyTop, 0.86f);
    const Stop stops[4] = {{0.0f, deep}, {190.0f, env_->skyTop}, {400.0f, env_->skyMid}, {VIRTUAL_H, env_->skyBottom}};
    sf::VertexArray va(sf::Quads);
    for (int i = 0; i < 3; ++i) {
        const float y0 = stops[i].y, y1 = stops[i + 1].y;
        va.append(sf::Vertex({0.0f, y0}, stops[i].c));
        va.append(sf::Vertex({VIRTUAL_W, y0}, stops[i].c));
        va.append(sf::Vertex({VIRTUAL_W, y1}, stops[i + 1].c));
        va.append(sf::Vertex({0.0f, y1}, stops[i + 1].c));
    }
    rt.draw(va);
}

void Background::drawStars(sf::RenderTarget& rt, float time) const {
    if (!env_->stars || stars_.empty()) return;
    sf::RenderStates add;
    add.blendMode = sf::BlendAdd;
    const float shiftX = std::fmod(camX_ * PPM * 0.008f, 4000.0f); // very slow drift for depth
    for (std::size_t i = 0; i < stars_.size(); ++i) {
        const Star& s = stars_[i];
        float x = std::fmod(s.x - shiftX + 4000.0f, VIRTUAL_W);
        const float tw = 0.62f + 0.38f * std::sin(time * s.speed + s.phase);
        const int a = static_cast<int>(clampf(110.0f + 145.0f * tw, 0.0f, 255.0f));
        const float r = s.size * (0.8f + 0.25f * tw);
        sf::CircleShape dot(r + 0.7f, 8);
        dot.setOrigin(r + 0.7f, r + 0.7f);
        dot.setPosition(x, s.y);
        dot.setFillColor(withAlpha(s.tint, a));
        rt.draw(dot, add);
        if (s.size > 2.5f) {
            // Cross-shaped sparkle for the brightest stars.
            sf::RectangleShape h({r * 5.4f, 1.2f});
            h.setOrigin(r * 2.7f, 0.6f);
            h.setPosition(x, s.y);
            h.setFillColor(withAlpha(s.tint, static_cast<int>(a * 0.42f)));
            rt.draw(h, add);
            sf::RectangleShape v({1.2f, r * 5.4f});
            v.setOrigin(0.6f, r * 2.7f);
            v.setPosition(x, s.y);
            v.setFillColor(withAlpha(s.tint, static_cast<int>(a * 0.42f)));
            rt.draw(v, add);
        }
    }
    if (shootLife_ > 0.0f) {
        const float t = clampf(shootLife_ / 0.62f, 0.0f, 1.0f);
        sf::RectangleShape streak({150.0f, 2.6f});
        streak.setOrigin(0.0f, 1.3f);
        streak.setPosition(shootX_, shootY_);
        streak.setRotation(-29.5f);
        streak.setFillColor(sf::Color(235, 242, 255, static_cast<int>(220.0f * t)));
        rt.draw(streak, add);
        glowCircle(rt, shootX_, shootY_, 4.5f, sf::Color(255, 255, 255), static_cast<int>(230.0f * t));
    }
}

void Background::drawCelestial(sf::RenderTarget& rt, float time) const {
    const float driftX = clampf(-camX_ * PPM * 0.012f, -260.0f, 260.0f);
    switch (env_->id) {
    case ENV_Countryside: {
        const float x = 1045.0f + driftX, y = 132.0f;
        softGlow(rt, x, y, 190.0f, env_->sun, 150);
        glowCircle(rt, x, y, 58.0f, withAlpha(env_->sun, 70), 70);
        glowCircle(rt, x, y, 48.0f, env_->sun, 255);
        glowCircle(rt, x - 13.0f, y - 14.0f, 26.0f, sf::Color(255, 250, 222), 150);
        break;
    }
    case ENV_Desert: {
        const float x = 1008.0f + driftX, y = 150.0f;
        softGlow(rt, x, y, 250.0f, sf::Color(255, 214, 140), 170);
        glowCircle(rt, x, y, 78.0f, withAlpha(sf::Color(255, 232, 168), 60), 60);
        glowCircle(rt, x, y, 64.0f, env_->sun, 255);
        glowCircle(rt, x - 16.0f, y - 18.0f, 34.0f, sf::Color(255, 252, 232), 165);
        // shimmering heat ring
        sf::CircleShape ring(96.0f + std::sin(time * 1.2f) * 4.0f, 48);
        ring.setOrigin(ring.getRadius(), ring.getRadius());
        ring.setPosition(x, y);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.5f);
        ring.setOutlineColor(sf::Color(255, 236, 188, 42));
        rt.draw(ring);
        break;
    }
    case ENV_Forest: {
        const float x = 1032.0f + driftX, y = 116.0f;
        softGlow(rt, x, y, 170.0f, env_->sun, 110);
        glowCircle(rt, x, y, 46.0f, withAlpha(env_->sun, 235), 235);
        glowCircle(rt, x - 12.0f, y - 12.0f, 22.0f, sf::Color(255, 255, 244), 150);
        break;
    }
    case ENV_Snow: {
        const float x = 1002.0f + driftX, y = 148.0f;
        softGlow(rt, x, y, 220.0f, sf::Color(210, 232, 255), 140);
        // icy halo ring
        sf::CircleShape ring(72.0f, 48);
        ring.setOrigin(72.0f, 72.0f);
        ring.setPosition(x, y);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(3.0f);
        ring.setOutlineColor(sf::Color(255, 255, 255, 76));
        rt.draw(ring);
        glowCircle(rt, x, y, 52.0f, env_->sun, 255);
        glowCircle(rt, x - 14.0f, y - 14.0f, 26.0f, sf::Color(255, 255, 255), 150);
        break;
    }
    case ENV_Volcano: {
        const float x = 918.0f + driftX, y = 214.0f + std::sin(time * 0.6f) * 3.0f;
        softGlow(rt, x, y, 260.0f, sf::Color(255, 120, 48), 170);
        glowCircle(rt, x, y, 72.0f, sf::Color(48, 20, 26), 255);
        sf::CircleShape rim(73.0f, 48);
        rim.setOrigin(73.0f, 73.0f);
        rim.setPosition(x, y);
        rim.setFillColor(sf::Color::Transparent);
        rim.setOutlineThickness(5.0f);
        rim.setOutlineColor(sf::Color(255, 150, 66, 235));
        rt.draw(rim);
        glowCircle(rt, x - 22.0f, y - 24.0f, 24.0f, sf::Color(255, 214, 140), 70);
        // dark eclipse arcs drifting across
        for (int i = 0; i < 2; ++i) {
            const float ox = std::sin(time * 0.22f + i * 2.3f) * 120.0f;
            glowCircle(rt, x + ox * 0.6f, y + 16.0f + i * 26.0f, 58.0f - i * 10.0f, sf::Color(40, 22, 32, 120), 120);
        }
        break;
    }
    case ENV_Moon: {
        // Bright little sun far away and a big blue planet hanging in the sky.
        {
            const float sx = 196.0f + driftX * 0.6f, sy = 96.0f;
            softGlow(rt, sx, sy, 100.0f, sf::Color(220, 232, 255), 120);
            glowCircle(rt, sx, sy, 24.0f, sf::Color(244, 248, 255), 255);
        }
        const float px = 986.0f + driftX * 1.2f, py = 152.0f;
        const float R = 88.0f;
        softGlow(rt, px, py, 230.0f, sf::Color(90, 150, 255), 130);
        // atmosphere ring
        glowCircle(rt, px, py, R + 8.0f, sf::Color(120, 180, 255, 80), 80);
        // ocean
        glowCircle(rt, px, py, R, sf::Color(44, 104, 214), 255);
        // draw continents inside a circular clip-like arrangement of ellipses
        struct Land { float dx, dy, rx, ry, rot; };
        const Land lands[] = {{-28, -22, 34, 22, -24.0f}, {16, 12, 28, 34, 18.0f}, {34, -34, 22, 12, 30.0f},
                              {-32, 34, 24, 12, -10.0f}, {-6, -50, 16, 8, 10.0f}};
        for (const Land& l : lands) {
            sf::CircleShape c(1.0f, 20);
            c.setOrigin(1.0f, 1.0f);
            c.setPosition(px + l.dx, py + l.dy);
            c.setScale(l.rx, l.ry);
            c.setRotation(l.rot);
            c.setFillColor(sf::Color(92, 196, 124, 235));
            rt.draw(c);
            sf::CircleShape c2(1.0f, 16);
            c2.setOrigin(1.0f, 1.0f);
            c2.setPosition(px + l.dx - l.rx * 0.18f, py + l.dy - l.ry * 0.2f);
            c2.setScale(l.rx * 0.5f, l.ry * 0.42f);
            c2.setRotation(l.rot);
            c2.setFillColor(sf::Color(132, 214, 132, 150));
            rt.draw(c2);
        }
        // wisps of cloud
        for (int i = 0; i < 4; ++i) {
            const float a = time * 0.08f + i * 1.7f;
            sf::CircleShape wisp(1.0f, 16);
            wisp.setOrigin(1.0f, 1.0f);
            wisp.setPosition(px + std::cos(a) * (R * 0.55f), py + std::sin(a * 1.3f) * (R * 0.5f));
            wisp.setScale(26.0f, 5.0f);
            wisp.setRotation(deg(a));
            wisp.setFillColor(sf::Color(240, 248, 255, 120));
            rt.draw(wisp);
        }
        // night side shading crescent
        sf::CircleShape shadeC(R, 48);
        shadeC.setOrigin(R, R);
        shadeC.setPosition(px + 14.0f, py + 6.0f);
        shadeC.setFillColor(sf::Color(6, 10, 32, 96));
        rt.draw(shadeC);
        // highlight
        sf::CircleShape hi(R * 0.26f, 24);
        hi.setOrigin(R * 0.26f, R * 0.26f);
        hi.setPosition(px - 30.0f, py - 34.0f);
        hi.setFillColor(sf::Color(210, 234, 255, 52));
        rt.draw(hi);
        break;
    }
    default: break;
    }
}

void Background::drawAurora(sf::RenderTarget& rt, float time) const {
    if (!env_->aurora) return;
    const sf::Color cols[3] = {sf::Color(96, 255, 184), sf::Color(98, 212, 255), sf::Color(176, 138, 255)};
    sf::RenderStates add;
    add.blendMode = sf::BlendAdd;
    for (int ribbon = 0; ribbon < 3; ++ribbon) {
        const float baseY = 96.0f + ribbon * 46.0f;
        const float speed = 0.22f + ribbon * 0.07f;
        const float phase = static_cast<float>(ribbon) * 1.9f;
        sf::VertexArray strip(sf::TriangleStrip);
        const int colsN = 33;
        for (int i = 0; i < colsN; ++i) {
            const float x = -20.0f + static_cast<float>(i) * ((VIRTUAL_W + 40.0f) / static_cast<float>(colsN - 1));
            const float wave = std::sin(x * 0.0062f + time * speed + phase) * 34.0f +
                               std::sin(x * 0.0137f - time * speed * 0.6f + phase * 2.1f) * 14.0f;
            const float cy = baseY + wave;
            const float h = 120.0f + 36.0f * std::sin(x * 0.008f + time * 0.4f + ribbon);
            const float pulse = 0.62f + 0.38f * std::sin(x * 0.011f + time * 0.9f + ribbon * 1.3f);
            const sf::Color c = cols[ribbon];
            strip.append(sf::Vertex({x, cy - h}, withAlpha(c, 0)));
            strip.append(sf::Vertex({x, cy - h * 0.35f}, withAlpha(c, static_cast<int>(66.0f * pulse))));
            strip.append(sf::Vertex({x, cy + 26.0f}, withAlpha(mixc(c, sf::Color(140, 110, 255), 0.4f), static_cast<int>(24.0f * pulse))));
        }
        rt.draw(strip, add);
    }
}

void Background::drawVolcanoes(sf::RenderTarget& rt, float time) const {
    if (!env_->lava) return;
    // Horizon lava glow.
    sf::VertexArray glow(sf::Quads);
    glow.append(sf::Vertex({0.0f, 330.0f}, sf::Color(255, 96, 36, 0)));
    glow.append(sf::Vertex({VIRTUAL_W, 330.0f}, sf::Color(255, 96, 36, 0)));
    glow.append(sf::Vertex({VIRTUAL_W, 560.0f}, sf::Color(255, 118, 44, 84)));
    glow.append(sf::Vertex({0.0f, 560.0f}, sf::Color(255, 118, 44, 84)));
    sf::RenderStates add;
    add.blendMode = sf::BlendAdd;
    rt.draw(glow, add);

    const float worldW = 2500.0f;
    const float shift = camX_ * PPM * 0.14f;
    const float vShiftY = clampf(camY_ * PPM * 0.05f, -24.0f, 40.0f);
    struct Cone { float x, w, h, baseY; };
    const Cone cones[2] = {{520.0f, 780.0f, 360.0f, 574.0f}, {1560.0f, 620.0f, 286.0f, 560.0f}};
    for (const Cone& c : cones) {
        float sx = std::fmod(c.x - shift, worldW);
        if (sx < 0.0f) sx += worldW;
        if (sx > worldW - 600.0f) sx -= worldW; // wrap copy
        if (sx < -c.w || sx > VIRTUAL_W + c.w) continue;
        const float base = c.baseY + vShiftY;
        const float topY = base - c.h;
        const float hw = c.w * 0.5f;
        const float craterHalf = c.w * 0.085f;
        const float cxTop = sx + (c.x > 1000.0f ? -12.0f : 10.0f); // little asymmetry
        // Main silhouette.
        const sf::Color body(52, 30, 40), bodyDark(36, 22, 32), bodyLit(88, 46, 52);
        std::vector<sf::Vector2f> pts{{sx - hw, base}, {sx - hw * 0.46f, base - c.h * 0.40f}, {cxTop - craterHalf * 2.2f, topY + 14.0f},
                                      {cxTop - craterHalf, topY}, {cxTop + craterHalf, topY},
                                      {cxTop + craterHalf * 2.2f, topY + 14.0f}, {sx + hw * 0.46f, base - c.h * 0.40f}, {sx + hw, base}};
        sf::ConvexShape shape;
        shape.setPointCount(pts.size());
        for (std::size_t i = 0; i < pts.size(); ++i) shape.setPoint(i, pts[i]);
        shape.setFillColor(body);
        rt.draw(shape);
        // Lit slope facet (left side catches the lava glow).
        sf::ConvexShape facet;
        facet.setPointCount(5);
        facet.setPoint(0, {sx - hw * 0.9f, base});
        facet.setPoint(1, {sx - hw * 0.42f, base - c.h * 0.40f});
        facet.setPoint(2, {cxTop - craterHalf * 1.7f, topY + 20.0f});
        facet.setPoint(3, {cxTop - craterHalf * 0.5f, topY + 8.0f});
        facet.setPoint(4, {sx - hw * 0.22f, base});
        facet.setFillColor(withAlpha(bodyLit, 140));
        rt.draw(facet);
        // Shadow facet.
        sf::ConvexShape shadow;
        shadow.setPointCount(4);
        shadow.setPoint(0, {cxTop + craterHalf * 1.2f, topY + 8.0f});
        shadow.setPoint(1, {cxTop + craterHalf * 2.3f, topY + 18.0f});
        shadow.setPoint(2, {sx + hw * 0.8f, base});
        shadow.setPoint(3, {sx + hw * 0.18f, base});
        shadow.setFillColor(withAlpha(bodyDark, 170));
        rt.draw(shadow);
        // Crater glow.
        softGlow(rt, cxTop, topY + 4.0f, c.w * 0.22f, sf::Color(255, 128, 48), 190);
        // Lava streams running down the slopes.
        for (int s = 0; s < 4; ++s) {
            const float off = (s - 1.5f) * craterHalf * 0.62f;
            const float len = c.h * (0.34f + 0.12f * s);
            const float sway = std::sin(time * 1.3f + s * 2.1f + c.x) * 7.0f;
            sf::VertexArray stream(sf::TriangleStrip);
            const int segs = 6;
            for (int i = 0; i <= segs; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(segs);
                const float px = cxTop + off + (off >= 0.0f ? 1.0f : -1.0f) * (t * c.w * 0.17f) + sway * t * t;
                const float py = topY + 6.0f + t * len;
                const float w = lerpf(4.2f, 1.2f, t) * (c.w / 700.0f + 0.55f);
                const sf::Color col = lerpColor(sf::Color(255, 236, 150), sf::Color(255, 92, 36), t);
                stream.append(sf::Vertex({px - w, py}, withAlpha(col, static_cast<int>(235.0f - 90.0f * t))));
                stream.append(sf::Vertex({px + w, py}, withAlpha(col, static_cast<int>(235.0f - 90.0f * t))));
            }
            rt.draw(stream, add);
        }
        // Slow smoke plume.
        for (int i = 0; i < 8; ++i) {
            const float t = std::fmod(time * 0.055f + static_cast<float>(i) / 8.0f + c.x * 0.0011f, 1.0f);
            const float px = cxTop + t * 170.0f + std::sin(t * 7.0f + time * 0.4f) * 14.0f;
            const float py = topY - 10.0f - t * 250.0f;
            const float r = 16.0f + t * 62.0f;
            const int a = static_cast<int>((1.0f - t) * 58.0f);
            sf::CircleShape smoke(r, 20);
            smoke.setOrigin(r, r);
            smoke.setPosition(px, py);
            smoke.setFillColor(sf::Color(58, 40, 50, a));
            rt.draw(smoke);
        }
        // Occasional spark burst at the crater.
        const float pulse = std::pow(std::max(0.0f, std::sin(time * 2.2f + c.x)), 6.0f);
        if (pulse > 0.05f) softGlow(rt, cxTop, topY, 30.0f + 26.0f * pulse, sf::Color(255, 190, 90), static_cast<int>(210.0f * pulse));
    }
}

void Background::drawMesas(sf::RenderTarget& rt, float parallax, float baseY, float shiftY,
                           sf::Color body, sf::Color cap, sf::Color strata) const {
    if (mesas_.empty()) return;
    const float worldW = 2600.0f;
    const float shift = camX_ * PPM * parallax;
    for (std::size_t i = 0; i < mesas_.size(); ++i) {
        const Mesa& m = mesas_[i];
        float sx = std::fmod(m.x - shift, worldW);
        if (sx < 0.0f) sx += worldW;
        for (int copy = 0; copy < 2; ++copy) {
            const float left = sx - copy * worldW - m.width * 0.5f;
            if (left > VIRTUAL_W + 40.0f || left + m.width < -40.0f) continue;
            const float top = baseY + shiftY - m.height;
            const float base = baseY + shiftY + 26.0f;
            const float bevel = std::min(30.0f, m.width * 0.14f);
            const float slope = std::min(52.0f, m.height * 0.42f);
            const sf::Color c = mixc(body, cap, 0.15f + m.colorMix * 0.35f);
            std::vector<sf::Vector2f> pts{{left, base}, {left + bevel * 0.5f, top + slope}, {left + bevel, top + slope * 0.45f},
                                          {left + bevel + 10.0f, top + 4.0f}, {left + bevel + 22.0f, top},
                                          {left + m.width - bevel - 24.0f, top}, {left + m.width - bevel - 12.0f, top + 4.0f},
                                          {left + m.width - bevel, top + slope * 0.45f}, {left + m.width - bevel * 0.5f, top + slope},
                                          {left + m.width, base}};
            sf::ConvexShape shape;
            shape.setPointCount(pts.size());
            for (std::size_t k = 0; k < pts.size(); ++k) shape.setPoint(k, pts[k]);
            shape.setFillColor(c);
            rt.draw(shape);
            // sunlit left face
            sf::ConvexShape lit;
            lit.setPointCount(4);
            lit.setPoint(0, {left, base});
            lit.setPoint(1, {left + bevel * 0.5f, top + slope});
            lit.setPoint(2, {left + bevel + 4.0f, top + 8.0f});
            lit.setPoint(3, {left + m.width * 0.14f, base});
            lit.setFillColor(withAlpha(lerpColor(c, env_->sun, 0.32f), 135));
            rt.draw(lit);
            // cap highlight line
            sf::RectangleShape capLine({m.width - bevel * 2.0f - 30.0f, 5.0f});
            capLine.setPosition(left + bevel + 20.0f, top + 3.0f);
            capLine.setFillColor(withAlpha(lerpColor(c, sf::Color::White, 0.32f), 150));
            rt.draw(capLine);
            // horizontal strata bands
            for (int k = 1; k <= 3; ++k) {
                const float yy = top + slope * 0.35f + k * (m.height * 0.17f);
                if (yy > base - 8.0f) break;
                sf::RectangleShape band({m.width * (0.78f - k * 0.05f), 3.0f});
                band.setPosition(left + m.width * 0.11f, yy);
                band.setFillColor(withAlpha(strata, 92));
                rt.draw(band);
            }
            // soft base shadow
            sf::RectangleShape foot({m.width * 1.04f, 14.0f});
            foot.setPosition(left - m.width * 0.02f, base - 14.0f);
            foot.setFillColor(withAlpha(strata, 46));
            rt.draw(foot);
        }
    }
}

void Background::drawRidge(sf::RenderTarget& rt, int layer, RidgeStyle style, sf::Color top, sf::Color bottom,
                           float parallax, float baseY, float amplitude, float freq, float snowFrom, bool rim) const {
    const float shiftX = camX_ * PPM * parallax + static_cast<float>(layer + 1) * 571.0f;
    const float shiftY = clampf(camY_ * PPM * parallax * 0.30f, -70.0f, 86.0f);
    const int count = static_cast<int>(VIRTUAL_W / kStep) + 3;
    std::vector<float> ys(static_cast<std::size_t>(count));
    std::vector<float> hs(static_cast<std::size_t>(count));
    std::vector<float> xs(static_cast<std::size_t>(count));
    sf::VertexArray strip(sf::TriangleStrip);
    strip.resize(static_cast<std::size_t>(count * 2));
    for (int i = 0; i < count; ++i) {
        const float x = -kStep + static_cast<float>(i) * kStep;
        const float u = (x + shiftX) / 120.0f;
        const float h = ridgeHeight(layer, u, style, amplitude, freq);
        const float y = baseY - shiftY - h;
        xs[static_cast<std::size_t>(i)] = x;
        ys[static_cast<std::size_t>(i)] = y;
        hs[static_cast<std::size_t>(i)] = h;
        strip[static_cast<std::size_t>(i * 2)] = sf::Vertex({x, y}, top);
        strip[static_cast<std::size_t>(i * 2 + 1)] = sf::Vertex({x, VIRTUAL_H + 8.0f}, bottom);
    }
    rt.draw(strip);
    if (rim) {
        // Confident sunlit rim along the crest for a crisp illustrative look.
        sf::VertexArray rimVA(sf::TriangleStrip);
        rimVA.resize(static_cast<std::size_t>(count * 2));
        const sf::Color rimC = withAlpha(lerpColor(top, sf::Color::White, 0.34f), 135);
        for (int i = 0; i < count; ++i) {
            const float x = xs[static_cast<std::size_t>(i)], y = ys[static_cast<std::size_t>(i)];
            rimVA[static_cast<std::size_t>(i * 2)] = sf::Vertex({x, y}, rimC);
            rimVA[static_cast<std::size_t>(i * 2 + 1)] = sf::Vertex({x, y + 4.0f}, withAlpha(top, 0));
        }
        rt.draw(rimVA);
    }
    // Snow caps sit on peaks above the threshold.
    if (env_->snowfall && snowFrom < 1.5f) {
        sf::VertexArray caps(sf::Triangles);
        const sf::Color capTop(255, 255, 255, 242), capBot(212, 230, 248, 188);
        const float cut = snowFrom * amplitude;
        for (int i = 0; i + 1 < count; ++i) {
            const float h0 = hs[static_cast<std::size_t>(i)], h1 = hs[static_cast<std::size_t>(i + 1)];
            if ((h0 + h1) * 0.5f <= cut) continue;
            float t0 = 0.0f, t1 = 0.0f;
            if (h0 > cut) t0 = clampf((h0 - cut) / std::max(1.0f, amplitude - cut) * 30.0f + 9.0f, 9.0f, 36.0f);
            if (h1 > cut) t1 = clampf((h1 - cut) / std::max(1.0f, amplitude - cut) * 30.0f + 9.0f, 9.0f, 36.0f);
            const float x0 = xs[static_cast<std::size_t>(i)], x1 = xs[static_cast<std::size_t>(i + 1)];
            const float y0 = ys[static_cast<std::size_t>(i)], y1 = ys[static_cast<std::size_t>(i + 1)];
            const float d0 = (h0 > cut) ? t0 : 0.0f, d1 = (h1 > cut) ? t1 : 0.0f;
            caps.append(sf::Vertex({x0, y0}, capTop));
            caps.append(sf::Vertex({x1, y1}, capTop));
            caps.append(sf::Vertex({x1, y1 + d1}, capBot));
            caps.append(sf::Vertex({x0, y0}, capTop));
            caps.append(sf::Vertex({x1, y1 + d1}, capBot));
            caps.append(sf::Vertex({x0, y0 + d0}, capBot));
        }
        rt.draw(caps);
    }
}

void Background::drawPines(sf::RenderTarget& rt, float parallax, float baseY, float amplitude, float freq, sf::Color color) const {
    const float shiftX = camX_ * PPM * parallax + 977.0f;
    const float shiftY = clampf(camY_ * PPM * parallax * 0.30f, -70.0f, 86.0f);
    const float spacing = 22.0f;
    sf::VertexArray tris(sf::Triangles);
    for (float x = -30.0f; x < VIRTUAL_W + 40.0f; x += spacing) {
        const float u = (x + shiftX) / 120.0f;
        const float h = ridgeHeight(2, u, RidgeStyle::Rolling, amplitude, freq);
        const float base = baseY - shiftY - h + 12.0f;
        const float seedv = hash01(static_cast<uint32_t>(x * 3.7f) + seed_);
        if (seedv < 0.22f) continue; // occasional clearings
        const float th = 26.0f + seedv * 34.0f;
        const float tw = th * 0.36f;
        const sf::Color c = lerpColor(color, seedv > 0.62f ? sf::Color(46, 122, 84) : sf::Color(20, 68, 54), seedv * 0.55f);
        // three stacked triangles form a stylised conifer
        for (int k = 0; k < 3; ++k) {
            const float yb = base - k * th * 0.24f;
            const float yt = yb - th * (0.58f - k * 0.05f);
            const float hw = tw * (1.0f - k * 0.22f);
            tris.append(sf::Vertex({x - hw, yb}, c));
            tris.append(sf::Vertex({x + hw, yb}, c));
            tris.append(sf::Vertex({x, yt}, c));
        }
    }
    rt.draw(tris);
}

void Background::drawCraterMarks(sf::RenderTarget& rt, float parallax, float baseY, float amplitude, float freq) const {
    const float shiftX = camX_ * PPM * parallax + 977.0f;
    const float shiftY = clampf(camY_ * PPM * parallax * 0.30f, -70.0f, 86.0f);
    const float spacing = 74.0f;
    for (float x = -60.0f; x < VIRTUAL_W + 80.0f; x += spacing) {
        const float seedv = hash01(static_cast<uint32_t>(x * 5.3f) + seed_ * 3u);
        if (seedv < 0.30f) continue;
        const float off = hash01(static_cast<uint32_t>(x * 2.1f) + seed_ * 7u) * 40.0f;
        const float px = x + off;
        const float u = (px + shiftX) / 120.0f;
        const float h = ridgeHeight(2, u, RidgeStyle::Craters, amplitude, freq);
        const float py = baseY - shiftY - h + 24.0f + seedv * 34.0f;
        const float rw = 14.0f + seedv * 26.0f;
        sf::CircleShape rim(rw, 22);
        rim.setOrigin(rw, rw);
        rim.setPosition(px, py);
        rim.setScale(1.0f, 0.32f);
        rim.setFillColor(sf::Color(30, 32, 52, 86));
        rt.draw(rim);
        sf::CircleShape inner(rw * 0.84f, 22);
        inner.setOrigin(rw * 0.84f, rw * 0.84f);
        inner.setPosition(px, py + 1.4f);
        inner.setScale(1.0f, 0.32f);
        inner.setFillColor(sf::Color(24, 26, 44, 72));
        rt.draw(inner);
        sf::CircleShape lip(rw, 22);
        lip.setOrigin(rw, rw);
        lip.setPosition(px, py - 2.0f);
        lip.setScale(1.0f, 0.34f);
        lip.setFillColor(sf::Color::Transparent);
        lip.setOutlineThickness(2.0f);
        lip.setOutlineColor(sf::Color(150, 154, 182, 64));
        rt.draw(lip);
    }
}

void Background::drawHaze(sf::RenderTarget& rt, float y, float height, float alpha) const {
    const sf::Color fog = env_->fog;
    sf::VertexArray va(sf::Quads);
    va.append(sf::Vertex({0.0f, y}, withAlpha(fog, 0)));
    va.append(sf::Vertex({VIRTUAL_W, y}, withAlpha(fog, 0)));
    va.append(sf::Vertex({VIRTUAL_W, y + height * 0.55f}, withAlpha(fog, static_cast<int>(alpha))));
    va.append(sf::Vertex({0.0f, y + height * 0.55f}, withAlpha(fog, static_cast<int>(alpha))));
    va.append(sf::Vertex({0.0f, y + height * 0.55f}, withAlpha(fog, static_cast<int>(alpha))));
    va.append(sf::Vertex({VIRTUAL_W, y + height * 0.55f}, withAlpha(fog, static_cast<int>(alpha))));
    va.append(sf::Vertex({VIRTUAL_W, y + height}, withAlpha(fog, 0)));
    va.append(sf::Vertex({0.0f, y + height}, withAlpha(fog, 0)));
    rt.draw(va);
}

void Background::drawClouds(sf::RenderTarget& rt, float time, int layer) const {
    if (!env_ || env_->planet || env_->lava) return;
    for (std::size_t i = 0; i < clouds_.size(); ++i) {
        const Cloud& c = clouds_[i];
        if (c.layer != layer) continue;
        const float sx = c.x - camX_ * PPM * (layer == 0 ? 0.020f : 0.032f);
        if (sx < -280.0f || sx > VIRTUAL_W + 280.0f) continue;
        const float s = c.scale;
        const sf::Color base = withAlpha(env_->cloud, c.alpha);
        const sf::Color lit = withAlpha(lerpColor(env_->cloud, sf::Color::White, 0.35f), std::min(255, c.alpha + 26));
        const sf::Color under = withAlpha(lerpColor(env_->cloud, env_->skyMid, 0.45f), static_cast<int>(c.alpha * 0.72f));
        auto puff = [&](float ox, float oy, float rr, sf::Color col) {
            sf::CircleShape cc(rr, 26);
            cc.setOrigin(rr, rr);
            cc.setPosition(sx + ox * s, c.y + oy * s);
            cc.setFillColor(col);
            rt.draw(cc);
        };
        puff(0.0f, 14.0f * s, 46.0f * s, under);
        puff(-56.0f * s, 6.0f, 34.0f * s, base);
        puff(56.0f * s, 8.0f, 36.0f * s, base);
        puff(-24.0f * s, -14.0f * s, 43.0f * s, base);
        puff(26.0f * s, -22.0f * s, 50.0f * s, lit);
        puff(-2.0f * s, -4.0f * s, 52.0f * s, base);
        // Elliptical soft belly (a plain rectangle would show hard corners).
        sf::CircleShape belly(76.0f * s, 28);
        belly.setOrigin(76.0f * s, 76.0f * s);
        belly.setPosition(sx, c.y + 16.0f * s);
        belly.setScale(1.0f, 0.24f);
        belly.setFillColor(base);
        rt.draw(belly);
        (void)time;
    }
}

void Background::drawBirds(sf::RenderTarget& rt, float time) const {
    if (weather_ != Weather::Pollen || !env_) return;
    for (int i = 0; i < 3; ++i) {
        const float speed = 26.0f + i * 6.0f;
        const float bx = std::fmod(240.0f + i * 310.0f + time * speed - camX_ * PPM * 0.03f + 4000.0f, VIRTUAL_W + 200.0f) - 100.0f;
        const float by = 118.0f + i * 34.0f + std::sin(time * 0.9f + i * 1.7f) * 10.0f;
        const float flap = std::sin(time * (7.0f + i) + i * 2.0f);
        const float span = 11.0f + i * 1.5f;
        for (int side = -1; side <= 1; side += 2) {
            sf::RectangleShape wing({span, 2.6f});
            wing.setOrigin(side > 0 ? 0.0f : span, 1.3f);
            wing.setPosition(bx, by);
            wing.setRotation(side * (-24.0f + flap * 26.0f));
            wing.setFillColor(sf::Color(48, 62, 78, 150));
            rt.draw(wing);
        }
    }
}

void Background::drawWeather(sf::RenderTarget& rt, float time) const {
    const float drag = 1.0f;
    for (std::size_t i = 0; i < motes_.size(); ++i) {
        const Mote& m = motes_[i];
        const float sx = m.x + (m.kind == 0 ? std::sin(time * 1.7f + m.phase) * 9.0f : 0.0f);
        const float sy = m.y;
        switch (m.kind) {
        case 0: { // snow / pollen dots
            sf::CircleShape c(m.size, 10);
            c.setOrigin(m.size, m.size);
            c.setPosition(sx, sy);
            c.setFillColor(withAlpha(m.color, static_cast<int>(m.color.a * (0.75f + 0.25f * std::sin(time * 2.3f + m.phase)))));
            rt.draw(c);
            break;
        }
        case 1: { // fluttering leaves
            const float rot = time * m.spin + m.phase;
            const float flutter = std::fabs(std::cos(rot * 1.25f));
            sf::CircleShape c(m.size, 12);
            c.setOrigin(m.size, m.size * 0.55f);
            c.setPosition(sx, sy);
            c.setRotation(deg(rot));
            c.setScale(1.35f * (0.35f + 0.65f * flutter), 0.72f);
            c.setFillColor(withAlpha(m.color, static_cast<int>(m.color.a * 0.92f)));
            rt.draw(c);
            sf::RectangleShape vein({m.size * 1.8f, 1.1f});
            vein.setOrigin(m.size * 0.6f, 0.55f);
            vein.setPosition(sx, sy);
            vein.setRotation(deg(rot));
            vein.setFillColor(sf::Color(60, 46, 30, 80));
            rt.draw(vein);
            break;
        }
        case 2: { // glowing embers / moon motes
            const bool ember = env_->embers;
            const int flick = static_cast<int>(m.color.a * (ember ? (0.55f + 0.45f * std::sin(time * 6.5f + m.phase)) : (0.7f + 0.3f * std::sin(time * 1.9f + m.phase))));
            sf::CircleShape c(m.size, 10);
            c.setOrigin(m.size, m.size);
            c.setPosition(sx, sy);
            c.setFillColor(withAlpha(m.color, flick));
            rt.draw(c);
            if (ember && m.size > 1.6f) {
                sf::CircleShape halo(m.size * 2.6f, 12);
                halo.setOrigin(m.size * 2.6f, m.size * 2.6f);
                halo.setPosition(sx, sy);
                halo.setFillColor(withAlpha(m.color, static_cast<int>(flick * 0.28f)));
                rt.draw(halo);
            }
            break;
        }
        case 3: { // desert sand streaks
            sf::RectangleShape streak({m.size * 9.0f, std::max(1.2f, m.size * 0.42f)});
            streak.setOrigin(m.size * 4.5f, m.size * 0.21f);
            streak.setPosition(sx, sy);
            streak.setRotation(-2.2f);
            streak.setFillColor(m.color);
            rt.draw(streak);
            break;
        }
        case 4: { // falling ash
            sf::RectangleShape a({m.size, m.size});
            a.setOrigin(m.size * 0.5f, m.size * 0.5f);
            a.setPosition(sx, sy);
            a.setRotation(deg(time * 0.8f + m.phase));
            a.setFillColor(m.color);
            rt.draw(a, sf::BlendAlpha);
            break;
        }
        default: break;
        }
    }
    (void)drag;
}

void Background::draw(sf::RenderTarget& rt, float time) const {
    if (!env_) return;
    const int id = env_->id;
    drawSky(rt);
    if (env_->stars) drawStars(rt, time);
    drawCelestial(rt, time);
    drawAurora(rt, time);
    drawBirds(rt, time);

    const float camPx = camX_ * PPM;
    (void)camPx;

    switch (id) {
    case ENV_Countryside: {
        drawClouds(rt, time, 0);
        drawClouds(rt, time, 1);
        drawRidge(rt, 0, RidgeStyle::Rolling, {128, 168, 200}, {170, 206, 226}, 0.10f, 512.0f, 152.0f, 0.86f);
        drawHaze(rt, 430.0f, 220.0f, 64);
        drawRidge(rt, 1, RidgeStyle::Rolling, {104, 169, 152}, {144, 198, 180}, 0.21f, 590.0f, 118.0f, 1.05f);
        drawRidge(rt, 2, RidgeStyle::Rolling, {88, 164, 94}, {112, 184, 114}, 0.40f, 666.0f, 84.0f, 1.32f);
        break;
    }
    case ENV_Desert: {
        drawClouds(rt, time, 0);
        drawRidge(rt, 0, RidgeStyle::Rolling, {205, 136, 96}, {238, 186, 138}, 0.09f, 520.0f, 92.0f, 0.82f);
        drawHaze(rt, 430.0f, 230.0f, 76);
        drawMesas(rt, 0.20f, 588.0f, clampf(camY_ * PPM * 0.20f * 0.30f, -70.0f, 86.0f),
                  {204, 126, 86}, {240, 168, 110}, {130, 74, 62});
        drawHaze(rt, 470.0f, 200.0f, 44);
        drawRidge(rt, 1, RidgeStyle::Dunes, {222, 152, 98}, {246, 202, 140}, 0.24f, 610.0f, 92.0f, 1.12f);
        drawRidge(rt, 2, RidgeStyle::Dunes, {232, 172, 106}, {244, 206, 148}, 0.44f, 674.0f, 68.0f, 1.45f);
        break;
    }
    case ENV_Forest: {
        drawClouds(rt, time, 0);
        drawRidge(rt, 0, RidgeStyle::Rolling, {62, 112, 114}, {104, 150, 142}, 0.09f, 512.0f, 150.0f, 0.92f);
        drawHaze(rt, 420.0f, 230.0f, 76);
        drawRidge(rt, 1, RidgeStyle::Rolling, {48, 100, 88}, {86, 138, 118}, 0.20f, 590.0f, 120.0f, 1.12f);
        drawPines(rt, 0.20f, 590.0f, 120.0f, 1.12f, {38, 84, 72});
        drawHaze(rt, 470.0f, 190.0f, 38);
        drawRidge(rt, 2, RidgeStyle::Rolling, {36, 92, 69}, {60, 124, 88}, 0.38f, 668.0f, 86.0f, 1.40f);
        drawPines(rt, 0.38f, 668.0f, 86.0f, 1.40f, {26, 72, 56});
        break;
    }
    case ENV_Snow: {
        drawClouds(rt, time, 0);
        drawRidge(rt, 0, RidgeStyle::Peaks, {145, 172, 202}, {198, 218, 238}, 0.08f, 508.0f, 196.0f, 0.92f, 0.44f);
        drawHaze(rt, 420.0f, 230.0f, 82);
        drawRidge(rt, 1, RidgeStyle::Peaks, {114, 148, 182}, {166, 192, 218}, 0.19f, 590.0f, 168.0f, 1.10f, 0.42f);
        drawRidge(rt, 2, RidgeStyle::Rolling, {200, 221, 240}, {232, 243, 252}, 0.38f, 676.0f, 86.0f, 1.28f, 0.10f);
        drawClouds(rt, time, 1);
        break;
    }
    case ENV_Volcano: {
        drawVolcanoes(rt, time);
        drawRidge(rt, 0, RidgeStyle::Peaks, {72, 40, 50}, {122, 58, 60}, 0.09f, 524.0f, 160.0f, 0.95f);
        drawHaze(rt, 440.0f, 220.0f, 70);
        drawRidge(rt, 1, RidgeStyle::Peaks, {46, 29, 38}, {88, 42, 46}, 0.21f, 604.0f, 132.0f, 1.16f);
        drawHaze(rt, 480.0f, 200.0f, 42);
        drawRidge(rt, 2, RidgeStyle::Rolling, {30, 22, 30}, {50, 30, 34}, 0.40f, 674.0f, 82.0f, 1.36f);
        break;
    }
    case ENV_Moon:
    default: {
        drawRidge(rt, 0, RidgeStyle::Peaks, {58, 62, 84}, {76, 80, 110}, 0.08f, 508.0f, 146.0f, 0.86f);
        drawRidge(rt, 1, RidgeStyle::Craters, {43, 47, 66}, {60, 64, 90}, 0.20f, 596.0f, 112.0f, 1.05f);
        drawCraterMarks(rt, 0.20f, 596.0f, 112.0f, 1.05f);
        drawRidge(rt, 2, RidgeStyle::Craters, {67, 71, 92}, {86, 90, 116}, 0.40f, 674.0f, 78.0f, 1.30f);
        drawCraterMarks(rt, 0.40f, 674.0f, 78.0f, 1.30f);
        break;
    }
    }
    drawWeather(rt, time);
}

} // namespace hca
