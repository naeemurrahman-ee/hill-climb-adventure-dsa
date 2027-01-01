#include "Terrain.h"
#include "GraphicsUtil.h"

#include <algorithm>
#include <cmath>

namespace hca {

void Terrain::generate(const EnvironmentConfig& env, uint32_t layoutSeed) {
    env_ = env;
    valid_ = true;
    layoutSeed_ = layoutSeed;
    envSeed_ = layoutSeed ^ env.seed;
    amp_ = env.hillAmp;
    freq_ = env.hillFreq;
    rough_ = env.roughness;
    finishX_ = env.length;
    minX_ = -18.0f;
    maxX_ = finishX_ + 18.0f;
    sampleStep_ = 0.75f;
    chunkSize_ = 24.0f;

    // Dense height samples for the Box2D chain, stored in our DynamicArray.
    // Vertices are stored RIGHT-TO-LEFT (decreasing x): Box2D 2.4 chain shapes
    // are one-sided with the collision normal on the right of each edge, which
    // for a right-to-left chain points UP toward the wheels.
    chain_.clear();
    const int chainCount = static_cast<int>((maxX_ - minX_) / sampleStep_ + 0.5f);
    chain_.reserve(static_cast<std::size_t>(chainCount) + 1);
    for (int i = 0; i <= chainCount; ++i) {
        float x = maxX_ - static_cast<float>(i) * sampleStep_;
        if (i == chainCount) x = minX_;
        chain_.push_back(b2Vec2(x, heightAt(x)));
    }

    // Chunked segments (24 m each) used for rendering culling and O(log n) lookup.
    segments_.clear();
    const int segCount = static_cast<int>(std::ceil((maxX_ - minX_) / chunkSize_));
    segments_.reserve(static_cast<std::size_t>(segCount));
    for (int s = 0; s < segCount; ++s) {
        TerrainSegment seg;
        seg.index = s;
        seg.startX = minX_ + static_cast<float>(s) * chunkSize_;
        seg.endX = std::min(seg.startX + chunkSize_, maxX_);
        seg.points.reserve(static_cast<std::size_t>((seg.endX - seg.startX) / sampleStep_) + 3);
        for (float x = seg.startX; x < seg.endX - 0.001f; x += sampleStep_)
            seg.points.push_back({x, heightAt(x)});
        seg.points.push_back({seg.endX, heightAt(seg.endX)});
        segments_.push_back(std::move(seg));
    }
    generateDecorations();
}

float Terrain::computeHeight(float x) const {
    const float startBlend = smoothstep(4.0f, 24.0f, x);
    if (startBlend <= 0.0001f) return 0.0f;
    const float phase = static_cast<float>(envSeed_ % 997U) * 0.013f;
    const float p = x * freq_;
    // Main rolling hills from four layered sine waves.
    const float big = 0.54f * std::sin(p * 0.047f + phase) +
                      0.28f * std::sin(p * 0.089f + phase * 1.9f + 1.2f) +
                      0.12f * std::sin(p * 0.171f + phase * 2.7f + 0.4f) +
                      0.06f * std::sin(p * 0.331f + phase * 0.6f + 2.0f);
    // Smooth fractal noise adds natural bumps without discontinuities.
    const float detail = 0.62f * fbm1(x * 0.105f * freq_ + phase * 1.7f, envSeed_ + 17U, 2) +
                         0.38f * valueNoise1(x * 0.43f * freq_ + phase, envSeed_ + 991U);
    float difficulty = 0.80f + 0.42f * smoothstep(env_.length * 0.16f, env_.length * 0.88f, x);
    float h = amp_ * (big + rough_ * 0.55f * detail) * difficulty * startBlend;
    // Ease the terrain toward a calm finishing plateau so the gate sits cleanly.
    const float finishFlatten = 1.0f - 0.72f * smoothstep(finishX_ - 2.0f, finishX_ + 9.0f, x);
    return h * finishFlatten;
}

float Terrain::heightAt(float x) const {
    if (!valid_) return 0.0f;
    return computeHeight(x);
}

float Terrain::slopeAt(float x) const {
    return (heightAt(x + 0.3f) - heightAt(x - 0.3f)) / 0.6f;
}

int Terrain::segmentAt(float x) const {
    if (segments_.empty()) return 0;
    // Binary search: first segment whose endX > x.
    int idx = dsa::lowerBoundIndex(segments_, [x](const TerrainSegment& s) { return x < s.endX; });
    return std::max(0, std::min(idx, static_cast<int>(segments_.size()) - 1));
}

void Terrain::generateDecorations() {
    static const DecorKind tallKinds[] = {DecorKind::Tree, DecorKind::Pine, DecorKind::Cactus,
                                          DecorKind::DeadTree, DecorKind::Crystal, DecorKind::Boulder};
    auto isTall = [](DecorKind k) {
        for (DecorKind t : tallKinds) if (t == k) return true;
        return false;
    };
    for (TerrainSegment& seg : segments_) {
        Rng rng(layoutSeed_ ^ (static_cast<uint32_t>(seg.index + 1) * 0x9e3779b1U) ^ env_.seed);
        float x = seg.startX + rng.range(0.5f, 2.4f);
        while (x < seg.endX - 0.4f) {
            const bool clearZone = (x > -2.0f && x < 8.0f) || std::fabs(x - finishX_) < 4.5f;
            const float r = rng.unit();
            float variant = rng.unit();
            const float sc = rng.range(0.86f, 1.22f);
            float step = rng.range(2.4f, 4.8f);
            DecorKind kind = DecorKind::Grass;
            float scale = sc;
            switch (env_.id) {
            case ENV_Countryside:
                if (r < 0.28f) { kind = DecorKind::Tree; scale = rng.range(1.0f, 1.35f); step = rng.range(4.2f, 6.5f); }
                else if (r < 0.40f) { kind = DecorKind::Rock; scale = sc * 0.85f; }
                else if (r < 0.64f) { kind = DecorKind::Bush; }
                else if (r < 0.88f) { kind = DecorKind::Grass; step = rng.range(1.8f, 3.2f); }
                else { kind = DecorKind::Flower; step = rng.range(1.8f, 3.2f); }
                break;
            case ENV_Desert:
                if (r < 0.33f) { kind = DecorKind::Cactus; scale = rng.range(1.0f, 1.35f); step = rng.range(4.5f, 7.0f); }
                else if (r < 0.55f) { kind = DecorKind::Rock; }
                else if (r < 0.68f) { kind = DecorKind::DeadTree; step = rng.range(5.0f, 8.0f); }
                else if (r < 0.82f) { kind = DecorKind::Boulder; step = rng.range(4.0f, 6.0f); }
                else { kind = DecorKind::Grass; variant = 0.95f; step = rng.range(2.0f, 3.4f); }
                break;
            case ENV_Forest:
                if (r < 0.36f) { kind = DecorKind::Pine; scale = rng.range(1.05f, 1.5f); step = rng.range(3.2f, 5.4f); }
                else if (r < 0.54f) { kind = DecorKind::Tree; scale = rng.range(1.0f, 1.4f); step = rng.range(3.8f, 6.0f); }
                else if (r < 0.66f) { kind = DecorKind::Bush; }
                else if (r < 0.78f) { kind = DecorKind::Mushroom; step = rng.range(2.0f, 3.6f); }
                else if (r < 0.84f) { kind = DecorKind::Rock; }
                else { kind = DecorKind::Grass; step = rng.range(1.8f, 3.0f); }
                break;
            case ENV_Snow:
                if (r < 0.34f) { kind = DecorKind::Pine; scale = rng.range(1.0f, 1.45f); step = rng.range(3.6f, 6.0f); }
                else if (r < 0.58f) { kind = DecorKind::SnowRock; }
                else if (r < 0.72f) { kind = DecorKind::IceSpike; step = rng.range(3.0f, 5.2f); }
                else if (r < 0.82f) { kind = DecorKind::Crystal; variant = 0.8f; }
                else if (r < 0.90f) { kind = DecorKind::Boulder; }
                else { kind = DecorKind::Rock; }
                break;
            case ENV_Volcano:
                if (r < 0.21f) { kind = DecorKind::DeadTree; scale = rng.range(0.95f, 1.3f); step = rng.range(4.5f, 7.0f); }
                else if (r < 0.48f) { kind = DecorKind::Rock; }
                else if (r < 0.66f) { kind = DecorKind::Boulder; step = rng.range(3.6f, 5.6f); }
                else if (r < 0.84f) { kind = DecorKind::LavaVent; step = rng.range(3.0f, 5.2f); }
                else { kind = DecorKind::Crystal; variant = 0.1f; step = rng.range(4.0f, 6.0f); }
                break;
            case ENV_Moon:
            default:
                if (r < 0.30f) { kind = DecorKind::Crystal; variant = 0.95f; scale = rng.range(0.9f, 1.35f); step = rng.range(4.5f, 7.5f); }
                else if (r < 0.66f) { kind = DecorKind::SnowRock; variant = 0.9f; }
                else if (r < 0.86f) { kind = DecorKind::Boulder; scale = rng.range(0.9f, 1.4f); }
                else { kind = DecorKind::Rock; }
                break;
            }
            if (clearZone && isTall(kind)) {
                kind = (env_.id == ENV_Countryside || env_.id == ENV_Forest) ? DecorKind::Grass : DecorKind::Rock;
                scale = rng.range(0.75f, 1.0f);
            }
            seg.decorations.push_back({kind, x, 0.0f, scale, variant});
            x += step + rng.range(0.0f, 1.4f);
        }
    }
}

// ===========================================================================
// Procedural vector art for terrain, decorations and the finish gate
// ===========================================================================
namespace {

struct Painter {
    sf::RenderTarget& rt;
    const Camera& cam;
    explicit Painter(sf::RenderTarget& target, const Camera& camera) : rt(target), cam(camera) {}
    sf::Vector2f p(float x, float y) const { return toSf(cam.worldToScreen({x, y})); }
    float px(float metres) const { return metres * cam.scale(); }
};

void ellipsePx(sf::RenderTarget& rt, float cx, float cy, float rx, float ry, sf::Color color) {
    sf::CircleShape c(1.0f, 24);
    c.setOrigin(1.0f, 1.0f);
    c.setScale(rx, ry);
    c.setPosition(cx, cy);
    c.setFillColor(color);
    rt.draw(c);
}
void circlePx(sf::RenderTarget& rt, float cx, float cy, float r, sf::Color color) {
    sf::CircleShape c(r, 28);
    c.setOrigin(r, r);
    c.setPosition(cx, cy);
    c.setFillColor(color);
    rt.draw(c);
}
void polyPx(sf::RenderTarget& rt, const std::vector<sf::Vector2f>& pts, sf::Color fill,
            sf::Color outline = sf::Color::Transparent, float outlineThickness = 0.0f) {
    if (pts.size() < 3) return;
    sf::ConvexShape shape;
    shape.setPointCount(pts.size());
    for (std::size_t i = 0; i < pts.size(); ++i) shape.setPoint(i, pts[i]);
    shape.setFillColor(fill);
    if (outlineThickness > 0.0f) { shape.setOutlineColor(outline); shape.setOutlineThickness(outlineThickness); }
    rt.draw(shape);
}
void branchPx(sf::RenderTarget& rt, float baseX, float baseY, float angleDeg, float length, float width, sf::Color color) {
    sf::RectangleShape r({width, length});
    r.setOrigin(width * 0.5f, length);
    r.setPosition(baseX, baseY);
    r.setRotation(angleDeg);
    r.setFillColor(color);
    rt.draw(r);
}

void drawTree(Painter& P, float sx, float sy, float u, float variant, float time) {
    const float sway = std::sin(time * 1.3f + sx * 0.015f) * 0.06f * u;
    ellipsePx(P.rt, sx + 0.1f * u, sy + 0.02f * u, 1.25f * u, 0.26f * u, sf::Color(10, 30, 20, 55));
    sf::RectangleShape trunk({0.34f * u, 2.0f * u});
    trunk.setOrigin(0.17f * u, 2.0f * u);
    trunk.setPosition(sx, sy + 0.05f * u);
    trunk.setFillColor(sf::Color(104, 70, 48));
    P.rt.draw(trunk);
    sf::RectangleShape bark({0.11f * u, 1.8f * u});
    bark.setOrigin(0.055f * u, 1.8f * u);
    bark.setPosition(sx - 0.07f * u, sy + 0.03f * u);
    bark.setFillColor(sf::Color(142, 98, 62));
    P.rt.draw(bark);
    const float bx = sx + sway;
    const sf::Color dark(static_cast<sf::Uint8>(40 + variant * 12), static_cast<sf::Uint8>(106 + variant * 14), 64);
    const sf::Color mid(static_cast<sf::Uint8>(58 + variant * 16), static_cast<sf::Uint8>(140 + variant * 14), 72);
    const sf::Color light(static_cast<sf::Uint8>(94 + variant * 14), static_cast<sf::Uint8>(176 + variant * 12), 86);
    circlePx(P.rt, bx - 0.62f * u, sy - 2.02f * u, 0.74f * u, dark);
    circlePx(P.rt, bx + 0.68f * u, sy - 2.12f * u, 0.80f * u, dark);
    circlePx(P.rt, bx, sy - 2.28f * u, 1.02f * u, dark);
    circlePx(P.rt, bx - 0.46f * u, sy - 2.36f * u, 0.68f * u, mid);
    circlePx(P.rt, bx + 0.42f * u, sy - 2.52f * u, 0.72f * u, mid);
    circlePx(P.rt, bx - 0.02f * u, sy - 2.75f * u, 0.78f * u, mid);
    circlePx(P.rt, bx - 0.28f * u, sy - 2.92f * u, 0.38f * u, light);
    circlePx(P.rt, bx + 0.36f * u, sy - 2.72f * u, 0.28f * u, light);
    circlePx(P.rt, bx - 0.55f * u, sy - 2.45f * u, 0.22f * u, light);
}

void drawPine(Painter& P, float sx, float sy, float u, float variant, float time, bool snowy) {
    const float sway = std::sin(time * 1.05f + sx * 0.018f) * 0.045f * u;
    ellipsePx(P.rt, sx + 0.1f * u, sy + 0.04f * u, 0.95f * u, 0.24f * u, sf::Color(10, 30, 20, 55));
    sf::RectangleShape trunk({0.28f * u, 1.15f * u});
    trunk.setOrigin(0.14f * u, 1.15f * u);
    trunk.setPosition(sx, sy + 0.04f * u);
    trunk.setFillColor(snowy ? sf::Color(92, 74, 70) : sf::Color(82, 58, 42));
    P.rt.draw(trunk);
    const float bx = sx + sway;
    const sf::Color c0(static_cast<sf::Uint8>(26 + variant * 8), static_cast<sf::Uint8>(82 + variant * 10), 68);
    const sf::Color c1(static_cast<sf::Uint8>(38 + variant * 10), static_cast<sf::Uint8>(108 + variant * 10), 76);
    const sf::Color c2(static_cast<sf::Uint8>(58 + variant * 12), static_cast<sf::Uint8>(134 + variant * 10), 88);
    auto layer = [&](float baseUp, float apexUp, float halfW, sf::Color col) {
        std::vector<sf::Vector2f> pts{{bx, sy - apexUp * u}, {bx - halfW * u, sy - baseUp * u}, {bx + halfW * u, sy - baseUp * u}};
        polyPx(P.rt, pts, col);
    };
    layer(0.86f, 2.62f, 1.02f, c0);
    layer(1.78f, 3.48f, 0.82f, c1);
    layer(2.62f, 4.30f, 0.60f, c2);
    if (snowy) {
        auto snow = [&](float baseUp, float apexUp, float halfW) {
            float t = 0.54f;
            float yb = apexUp - (apexUp - baseUp) * t;
            const float innerUp = yb - 0.07f * (apexUp - baseUp);
            std::vector<sf::Vector2f> pts{{bx, sy - apexUp * u}, {bx + halfW * t * u, sy - yb * u},
                                          {bx, sy - innerUp * u},
                                          {bx - halfW * t * u, sy - yb * u}};
            polyPx(P.rt, pts, sf::Color(250, 253, 255));
        };
        snow(0.86f, 2.62f, 1.02f);
        snow(1.78f, 3.48f, 0.82f);
        snow(2.62f, 4.30f, 0.60f);
        circlePx(P.rt, bx, sy - 4.3f * u, 0.19f * u, sf::Color(255, 255, 255));
    }
}

void drawCactus(Painter& P, float sx, float sy, float u, float variant) {
    ellipsePx(P.rt, sx + 0.1f * u, sy + 0.02f * u, 0.85f * u, 0.22f * u, sf::Color(60, 35, 20, 55));
    const sf::Color dark(42, 118, 82), main(72, 162, 108), light(118, 198, 134);
    auto part = [&](float x, float up, float w, float h, float rad) {
        sf::FloatRect r(x - w * 0.5f, sy - up - h, w, h);
        drawRoundedRect(P.rt, r, rad, dark);
        drawRoundedRect(P.rt, {r.left + w * 0.17f, r.top + h * 0.04f, w * 0.66f, h * 0.94f}, rad * 0.7f, main);
        drawRoundedRect(P.rt, {r.left + w * 0.24f, r.top + h * 0.06f, w * 0.17f, h * 0.86f}, rad * 0.4f, light);
    };
    // arms first, then the main trunk
    const bool leftArm = variant < 0.55f;
    const bool rightArm = variant > 0.25f;
    if (leftArm) {
        drawRoundedRect(P.rt, {sx - 0.92f * u, sy - 1.64f * u, 0.78f * u, 0.34f * u}, 0.15f * u, dark);
        drawRoundedRect(P.rt, {sx - 0.88f * u, sy - 1.58f * u, 0.70f * u, 0.22f * u}, 0.10f * u, main);
        part(sx - 0.72f * u, 2.34f * u, 0.36f * u, 0.86f * u, 0.16f * u);
    }
    if (rightArm) {
        drawRoundedRect(P.rt, {sx + 0.14f * u, sy - 2.02f * u, 0.80f * u, 0.34f * u}, 0.15f * u, dark);
        drawRoundedRect(P.rt, {sx + 0.18f * u, sy - 1.96f * u, 0.72f * u, 0.22f * u}, 0.10f * u, main);
        part(sx + 0.74f * u, 2.78f * u, 0.36f * u, 0.92f * u, 0.16f * u);
    }
    part(sx, 2.65f * u, 0.58f * u, 2.65f * u, 0.26f * u);
    // tiny spines
    const sf::Color spine(226, 236, 178, 150);
    for (int i = 0; i < 5; ++i) {
        float yy = sy - (0.55f + i * 0.43f) * u;
        branchPx(P.rt, sx - 0.24f * u, yy, -64.0f, 0.16f * u, 2.0f, spine);
        branchPx(P.rt, sx + 0.24f * u, yy, 64.0f, 0.16f * u, 2.0f, spine);
    }
    if (variant > 0.72f) {
        circlePx(P.rt, sx - 0.08f * u, sy - 2.68f * u, 0.11f * u, sf::Color(255, 118, 138));
        circlePx(P.rt, sx + 0.11f * u, sy - 2.66f * u, 0.09f * u, sf::Color(255, 206, 92));
    }
}

void drawRockLike(Painter& P, float sx, float sy, float u, float variant, sf::Color base, sf::Color light,
                  sf::Color dark, bool snowCap) {
    const float hw = (0.62f + variant * 0.22f) * u, hh = (0.52f + variant * 0.28f) * u;
    ellipsePx(P.rt, sx, sy + 0.02f * u, hw * 1.12f, 0.16f * u, sf::Color(0, 0, 0, 48));
    std::vector<sf::Vector2f> pts{{sx - hw, sy}, {sx - hw * 0.92f, sy - hh * 0.55f}, {sx - hw * 0.40f, sy - hh},
                                  {sx + hw * 0.28f, sy - hh * 0.96f}, {sx + hw * 0.86f, sy - hh * 0.58f},
                                  {sx + hw, sy - hh * 0.08f}, {sx + hw * 0.70f, sy + 0.02f * u}, {sx - hw * 0.55f, sy + 0.03f * u}};
    polyPx(P.rt, pts, base);
    polyPx(P.rt, {{sx - hw * 0.72f, sy - 0.03f * u}, {sx - hw * 0.66f, sy - hh * 0.56f}, {sx - hw * 0.32f, sy - hh * 0.88f},
                  {sx - hw * 0.08f, sy - hh * 0.48f}, {sx - hw * 0.28f, sy - 0.02f * u}}, light);
    polyPx(P.rt, {{sx + hw * 0.15f, sy - 0.02f * u}, {sx + hw * 0.25f, sy - hh * 0.42f}, {sx + hw * 0.64f, sy - hh * 0.10f},
                  {sx + hw * 0.62f, sy + 0.0f}}, dark);
    if (snowCap) {
        std::vector<sf::Vector2f> cap{{sx - hw * 0.58f, sy - hh * 0.76f}, {sx - hw * 0.32f, sy - hh * 1.02f},
                                      {sx + hw * 0.24f, sy - hh * 1.04f}, {sx + hw * 0.62f, sy - hh * 0.76f},
                                      {sx + hw * 0.28f, sy - hh * 0.72f}, {sx - hw * 0.08f, sy - hh * 0.86f},
                                      {sx - hw * 0.34f, sy - hh * 0.72f}};
        polyPx(P.rt, cap, sf::Color(249, 253, 255));
    }
}

void drawDeadTree(Painter& P, float sx, float sy, float u, float variant, bool glowTint) {
    ellipsePx(P.rt, sx, sy + 0.02f * u, 0.95f * u, 0.2f * u, sf::Color(0, 0, 0, 45));
    const sf::Color c = glowTint ? sf::Color(60, 44, 45) : sf::Color(92, 70, 54);
    const sf::Color hi = glowTint ? sf::Color(88, 62, 58) : sf::Color(126, 96, 68);
    sf::RectangleShape trunk({0.30f * u, 2.55f * u});
    trunk.setOrigin(0.15f * u, 2.55f * u);
    trunk.setPosition(sx, sy + 0.03f * u);
    trunk.setRotation(-4.0f + variant * 8.0f);
    trunk.setFillColor(c);
    P.rt.draw(trunk);
    branchPx(P.rt, sx - 0.02f * u, sy - 1.25f * u, -52.0f - variant * 10.0f, 1.15f * u, 0.16f * u, c);
    branchPx(P.rt, sx + 0.03f * u, sy - 1.62f * u, 46.0f + variant * 12.0f, 1.05f * u, 0.15f * u, c);
    branchPx(P.rt, sx - 0.62f * u, sy - 1.92f * u, -32.0f, 0.65f * u, 0.10f * u, hi);
    branchPx(P.rt, sx + 0.55f * u, sy - 2.34f * u, 30.0f, 0.58f * u, 0.10f * u, hi);
}

void drawCrystal(Painter& P, float sx, float sy, float u, const EnvironmentConfig& env, float variant, float time) {
    const bool ice = variant > 0.5f;
    sf::Color glow = ice ? sf::Color(146, 222, 255) : env.accent;
    sf::Color base = ice ? sf::Color(135, 210, 250) : lerpColor(env.accent, sf::Color(255, 220, 130), 0.35f);
    sf::Color light = lerpColor(base, sf::Color::White, 0.55f);
    sf::Color dark = shade(base, 0.62f);
    ellipsePx(P.rt, sx, sy + 0.02f * u, 1.0f * u, 0.26f * u, withAlpha(glow, 42 + static_cast<int>(16.0f * std::sin(time * 2.0f + sx))));
    polyPx(P.rt, {{sx - 0.52f * u, sy}, {sx - 0.34f * u, sy - 0.72f * u}, {sx - 0.06f * u, sy - 1.28f * u}, {sx + 0.20f * u, sy - 0.62f * u}, {sx + 0.48f * u, sy}}, dark);
    polyPx(P.rt, {{sx - 0.05f * u, sy}, {sx - 0.02f * u, sy - 1.86f * u}, {sx + 0.34f * u, sy - 0.95f * u}, {sx + 0.46f * u, sy}}, base);
    polyPx(P.rt, {{sx - 0.02f * u, sy - 1.86f * u}, {sx + 0.10f * u, sy - 0.92f * u}, {sx + 0.02f * u, sy}, {sx - 0.05f * u, sy}}, light);
    polyPx(P.rt, {{sx - 0.66f * u, sy}, {sx - 0.56f * u, sy - 0.55f * u}, {sx - 0.36f * u, sy - 0.85f * u}, {sx - 0.28f * u, sy}}, base);
    circlePx(P.rt, sx - 0.02f * u, sy - 1.74f * u, 0.09f * u, withAlpha(sf::Color::White, 215));
}

void drawGrassTuft(Painter& P, float sx, float sy, float u, const EnvironmentConfig& env, float variant, float time) {
    sf::Color col = variant > 0.9f ? sf::Color(204, 176, 96) : lerpColor(env.groundTop, env.groundLine, 0.55f);
    if (env.id == ENV_Moon) col = sf::Color(150, 152, 172);
    sf::VertexArray blades(sf::Triangles);
    const int count = 5;
    for (int i = 0; i < count; ++i) {
        float off = (i - count * 0.5f + 0.5f) * 0.17f * u;
        float len = (0.42f + 0.12f * ((i * 7) % 3)) * u;
        float sway = (0.12f + 0.10f * std::sin(time * 2.1f + sx * 0.03f + i)) * u;
        sf::Vector2f base(sx + off, sy + 0.04f * u);
        sf::Vector2f left(sx + off - 0.055f * u, sy + 0.04f * u);
        sf::Vector2f tip(sx + off + sway + 0.05f * u, sy - len);
        blades.append(sf::Vertex(base, shade(col, 0.88f)));
        blades.append(sf::Vertex(left, col));
        blades.append(sf::Vertex(tip, lerpColor(col, sf::Color::White, 0.15f)));
    }
    P.rt.draw(blades);
}

void drawFlower(Painter& P, float sx, float sy, float u, const EnvironmentConfig& env, float variant, float time) {
    sf::Color stem(72, 152, 84);
    sf::Vector2f top(sx + std::sin(time * 1.8f + sx * 0.02f) * 0.05f * u, sy - 0.62f * u);
    branchPx(P.rt, sx, sy + 0.02f * u, 2.0f, 0.60f * u, 0.055f * u, stem);
    ellipsePx(P.rt, sx + 0.10f * u, sy - 0.25f * u, 0.14f * u, 0.065f * u, sf::Color(84, 166, 88));
    sf::Color petal = variant < 0.3f ? sf::Color(255, 250, 240) : (variant < 0.6f ? sf::Color(255, 148, 176) : (variant < 0.85f ? env.accent : sf::Color(190, 156, 255)));
    for (int i = 0; i < 5; ++i) {
        float a = i * TAU / 5.0f + 0.3f;
        circlePx(P.rt, top.x + std::cos(a) * 0.135f * u, top.y + std::sin(a) * 0.135f * u, 0.11f * u, petal);
    }
    circlePx(P.rt, top.x, top.y, 0.085f * u, sf::Color(255, 206, 74));
}

void drawMushroom(Painter& P, float sx, float sy, float u, float variant) {
    ellipsePx(P.rt, sx, sy + 0.02f * u, 0.36f * u, 0.09f * u, sf::Color(0, 0, 0, 35));
    sf::RectangleShape stem({0.18f * u, 0.42f * u});
    stem.setOrigin(0.09f * u, 0.42f * u);
    stem.setPosition(sx, sy);
    stem.setFillColor(sf::Color(246, 236, 212));
    P.rt.draw(stem);
    const sf::Color cap = variant < 0.5f ? sf::Color(228, 74, 62) : sf::Color(244, 142, 56);
    ellipsePx(P.rt, sx, sy - 0.46f * u, 0.38f * u, 0.15f * u, sf::Color(236, 222, 196));
    ellipsePx(P.rt, sx, sy - 0.57f * u, 0.38f * u, 0.22f * u, cap);
    ellipsePx(P.rt, sx - 0.10f * u, sy - 0.63f * u, 0.10f * u, 0.055f * u, sf::Color(255, 236, 214));
    circlePx(P.rt, sx + 0.13f * u, sy - 0.60f * u, 0.055f * u, sf::Color(255, 244, 224));
    circlePx(P.rt, sx - 0.20f * u, sy - 0.51f * u, 0.04f * u, sf::Color(255, 244, 224));
}

void drawIceSpike(Painter& P, float sx, float sy, float u, float variant) {
    auto spike = [&](float ox, float height, float width, sf::Color col, sf::Color hi) {
        polyPx(P.rt, {{sx + ox - width * 0.5f, sy + 0.03f * u}, {sx + ox + 0.04f * u, sy - height}, {sx + ox + width * 0.5f, sy + 0.03f * u}}, col);
        polyPx(P.rt, {{sx + ox - width * 0.12f, sy + 0.03f * u}, {sx + ox + 0.04f * u, sy - height}, {sx + ox + 0.10f * u, sy + 0.03f * u}}, hi);
    };
    const float k = 0.82f + variant * 0.36f;
    spike(-0.28f * u, 0.62f * u * k, 0.34f * u, sf::Color(126, 190, 236), sf::Color(206, 238, 255));
    spike(0.26f * u, 0.78f * u * k, 0.36f * u, sf::Color(112, 178, 230), sf::Color(194, 232, 255));
    spike(0.0f, 1.15f * u * k, 0.42f * u, sf::Color(154, 214, 248), sf::Color(236, 250, 255));
    ellipsePx(P.rt, sx, sy + 0.04f * u, 0.55f * u, 0.11f * u, sf::Color(248, 252, 255));
}

void drawLavaVent(Painter& P, float sx, float sy, float u, const EnvironmentConfig& env, float time) {
    const float pulse = 0.75f + 0.25f * std::sin(time * 3.0f + sx * 0.3f);
    ellipsePx(P.rt, sx, sy - 0.02f * u, 0.95f * u, 0.24f * u, sf::Color(22, 16, 20, 160));
    ellipsePx(P.rt, sx, sy - 0.02f * u, 0.76f * u, 0.15f * u, withAlpha(env.accent, static_cast<int>(150 * pulse)));
    ellipsePx(P.rt, sx, sy - 0.03f * u, 0.45f * u, 0.075f * u, withAlpha(sf::Color(255, 226, 132), static_cast<int>(185 * pulse)));
    for (int i = 0; i < 4; ++i) {
        float off = (i - 1.5f) * 0.24f * u;
        float len = (0.22f + 0.08f * (i % 2)) * u;
        branchPx(P.rt, sx + off, sy + 0.02f * u, (i - 1.5f) * 34.0f, len, 0.055f * u, withAlpha(env.accent, static_cast<int>(210 * pulse)));
    }
    polyPx(P.rt, {{sx - 0.86f * u, sy + 0.05f * u}, {sx - 0.66f * u, sy - 0.22f * u}, {sx - 0.36f * u, sy - 0.10f * u}, {sx - 0.2f * u, sy + 0.05f * u}}, sf::Color(40, 30, 35));
    polyPx(P.rt, {{sx + 0.82f * u, sy + 0.05f * u}, {sx + 0.58f * u, sy - 0.26f * u}, {sx + 0.30f * u, sy - 0.12f * u}, {sx + 0.2f * u, sy + 0.05f * u}}, sf::Color(44, 32, 36));
}

} // namespace

void Terrain::drawDecoration(sf::RenderTarget& rt, const Camera& cam, const Decoration& d, float time) const {
    const float left = cam.x() - cam.halfWidth() - 1.0f;
    const float right = cam.x() + cam.halfWidth() + 1.0f;
    if (d.x < left - 4.5f || d.x > right + 4.5f) return;
    Painter P(rt, cam);
    const float u = P.px(d.scale);
    const sf::Vector2f base = P.p(d.x, heightAt(d.x) + d.yOffset);
    const float sx = base.x, sy = base.y;
    if (sy < -P.px(3.0f) || sy > VIRTUAL_H + P.px(3.0f)) return;
    switch (d.kind) {
    case DecorKind::Tree: drawTree(P, sx, sy, u, d.variant, time); break;
    case DecorKind::Pine: drawPine(P, sx, sy, u, d.variant, time, env_.snowfall); break;
    case DecorKind::Bush: {
        ellipsePx(rt, sx, sy + 0.02f * u, 0.8f * u, 0.18f * u, sf::Color(0, 0, 0, 40));
        const sf::Color a(46, 124, 64), b(66, 148, 74), c(98, 180, 88);
        circlePx(rt, sx - 0.38f * u, sy - 0.30f * u, 0.40f * u, a);
        circlePx(rt, sx + 0.36f * u, sy - 0.32f * u, 0.42f * u, a);
        circlePx(rt, sx, sy - 0.45f * u, 0.50f * u, b);
        circlePx(rt, sx - 0.12f * u, sy - 0.56f * u, 0.28f * u, c);
        if (d.variant > 0.55f) {
            circlePx(rt, sx - 0.32f * u, sy - 0.40f * u, 0.06f * u, sf::Color(255, 132, 152));
            circlePx(rt, sx + 0.25f * u, sy - 0.48f * u, 0.06f * u, sf::Color(255, 208, 92));
        }
        break;
    }
    case DecorKind::Grass: drawGrassTuft(P, sx, sy, u, env_, d.variant, time); break;
    case DecorKind::Flower: drawFlower(P, sx, sy, u, env_, d.variant, time); break;
    case DecorKind::Mushroom: drawMushroom(P, sx, sy, u, d.variant); break;
    case DecorKind::Cactus: drawCactus(P, sx, sy, u, d.variant); break;
    case DecorKind::Rock: {
        if (env_.id == ENV_Volcano) drawRockLike(P, sx, sy, u * 0.8f, d.variant, sf::Color(54, 43, 47), sf::Color(86, 66, 64), sf::Color(30, 24, 30), false);
        else if (env_.id == ENV_Desert) drawRockLike(P, sx, sy, u * 0.82f, d.variant, sf::Color(166, 118, 82), sf::Color(206, 158, 108), sf::Color(112, 78, 62), false);
        else if (env_.id == ENV_Snow) drawRockLike(P, sx, sy, u * 0.8f, d.variant, sf::Color(128, 146, 170), sf::Color(178, 196, 216), sf::Color(86, 104, 132), true);
        else if (env_.id == ENV_Moon) drawRockLike(P, sx, sy, u * 0.82f, d.variant, sf::Color(112, 114, 134), sf::Color(158, 160, 178), sf::Color(78, 80, 100), false);
        else drawRockLike(P, sx, sy, u * 0.82f, d.variant, sf::Color(132, 134, 142), sf::Color(178, 180, 188), sf::Color(88, 92, 104), false);
        break;
    }
    case DecorKind::Boulder:
        if (env_.id == ENV_Moon) drawRockLike(P, sx, sy, u * 1.16f, d.variant, sf::Color(124, 126, 148), sf::Color(172, 174, 192), sf::Color(82, 84, 106), false);
        else if (env_.id == ENV_Desert) drawRockLike(P, sx, sy, u * 1.12f, d.variant, sf::Color(150, 104, 76), sf::Color(194, 144, 102), sf::Color(100, 70, 58), false);
        else drawRockLike(P, sx, sy, u * 1.12f, d.variant, sf::Color(84, 86, 102), sf::Color(126, 130, 148), sf::Color(56, 58, 72), env_.snowfall);
        break;
    case DecorKind::SnowRock:
        if (env_.id == ENV_Moon) drawRockLike(P, sx, sy, u * 0.95f, d.variant, sf::Color(104, 106, 128), sf::Color(148, 150, 170), sf::Color(72, 74, 96), false);
        else drawRockLike(P, sx, sy, u * 0.92f, d.variant, sf::Color(122, 142, 168), sf::Color(170, 192, 214), sf::Color(82, 102, 130), true);
        break;
    case DecorKind::DeadTree: drawDeadTree(P, sx, sy, u, d.variant, env_.id == ENV_Volcano); break;
    case DecorKind::Crystal: drawCrystal(P, sx, sy, u, env_, d.variant, time); break;
    case DecorKind::IceSpike: drawIceSpike(P, sx, sy, u, d.variant); break;
    case DecorKind::LavaVent: drawLavaVent(P, sx, sy, u, env_, time); break;
    }
}

void Terrain::drawFinishGate(sf::RenderTarget& rt, const Camera& cam, const sf::Font& font, float time) const {
    auto p = [&](float x, float y) { return toSf(cam.worldToScreen({x, y})); };
    const float baseCenter = heightAt(finishX_);
    const float top = baseCenter + 4.55f;
    const float xL = finishX_ - 1.95f, xR = finishX_ + 1.95f;
    const float yL = heightAt(xL), yR = heightAt(xR);
    const float postW = 0.26f * cam.scale();
    for (int side = 0; side < 2; ++side) {
        const float pxw = side == 0 ? xL : xR;
        const float groundY = side == 0 ? yL : yR;
        sf::Vector2f b = p(pxw, groundY);
        sf::Vector2f t = p(pxw, top + 0.25f);
        sf::RectangleShape post({postW, b.y - t.y});
        post.setPosition(t.x - postW * 0.5f, t.y);
        post.setFillColor(sf::Color(72, 58, 72));
        rt.draw(post);
        sf::RectangleShape shine({postW * 0.34f, b.y - t.y});
        shine.setPosition(t.x - postW * 0.5f + postW * 0.12f, t.y);
        shine.setFillColor(sf::Color(116, 96, 112));
        rt.draw(shine);
        // accent bands
        for (int k = 0; k < 3; ++k) {
            sf::RectangleShape band({postW * 1.08f, 0.16f * cam.scale()});
            band.setPosition(t.x - postW * 0.54f, t.y + (b.y - t.y) * (0.18f + k * 0.27f));
            band.setFillColor(env_.uiAccent);
            rt.draw(band);
        }
        circlePx(rt, b.x, b.y, postW * 0.82f, sf::Color(52, 42, 56));
        circlePx(rt, b.x, b.y, postW * 0.42f, env_.uiAccent);
        // flag on top
        sf::Vector2f f0 = p(pxw, top + 0.55f);
        sf::Vector2f f1 = p(pxw + (side == 0 ? 0.72f : -0.72f), top + 0.36f);
        sf::Vector2f f2 = p(pxw, top + 0.16f);
        polyPx(rt, {f0, f1, f2}, env_.uiAccent);
    }
    // Checkered banner in world space (projected to screen).
    const float bannerTop = top - 0.72f, bannerBottom = top - 0.02f;
    const int cols = 12;
    const sf::Color cream(250, 246, 236), ink(38, 34, 48);
    std::vector<sf::Vector2f> quad(4);
    for (int row = 0; row < 2; ++row) {
        for (int c = 0; c < cols; ++c) {
            float x0 = xL + (xR - xL) * static_cast<float>(c) / cols;
            float x1 = xL + (xR - xL) * static_cast<float>(c + 1) / cols;
            float y0 = lerpf(bannerTop, bannerBottom, row * 0.5f);
            float y1 = lerpf(bannerTop, bannerBottom, (row + 1) * 0.5f);
            quad[0] = p(x0, y0); quad[1] = p(x1, y0); quad[2] = p(x1, y1); quad[3] = p(x0, y1);
            polyPx(rt, quad, ((row + c) % 2 == 0) ? cream : ink);
        }
    }
    // Rounded dark sign plate in the middle.
    const sf::Vector2f c = p(finishX_, (bannerTop + bannerBottom) * 0.5f);
    const float sw = 2.45f * cam.scale(), sh = 0.84f * cam.scale();
    drawRoundedRect(rt, {c.x - sw * 0.5f, c.y - sh * 0.5f, sw, sh}, sh * 0.34f, sf::Color(34, 32, 48, 242), env_.uiAccent, std::max(2.0f, sh * 0.09f));
    const int fontSize = std::max(11, static_cast<int>(sh * 0.58f));
    // A tiny bobbing bounce makes the sign feel alive when the player arrives.
    const float bob = std::sin(time * 2.5f) * 1.0f;
    drawText(rt, font, "FINISH", c.x, c.y - fontSize * 0.52f + bob, fontSize, sf::Color(255, 246, 230), TextAlign::Center);
}

void Terrain::draw(sf::RenderTarget& rt, const Camera& cam, const sf::Font& font, float time) const {
    if (!valid_) return;
    const float left = cam.x() - cam.halfWidth() - 1.5f;
    const float right = cam.x() + cam.halfWidth() + 1.5f;
    if (right < minX_ || left > maxX_) return;
    const float x0 = std::max(minX_, left);
    const float x1 = std::min(maxX_, right);
    if (x1 <= x0) return;

    auto p = [&](float x, float y) { return toSf(cam.worldToScreen({x, y})); };
    const int samples = std::max(2, static_cast<int>(std::ceil((x1 - x0) / sampleStep_)));
    auto sampleX = [&](int i) { return x0 + (x1 - x0) * static_cast<float>(i) / static_cast<float>(samples); };

    // 1) Deep soil body: triangle strip from surface to below the screen.
    sf::VertexArray body(sf::TriangleStrip);
    body.resize(static_cast<std::size_t>(2 * (samples + 1)));
    for (int i = 0; i <= samples; ++i) {
        const float x = sampleX(i);
        const float h = heightAt(x);
        const sf::Vector2f top = p(x, h);
        const sf::Color cTop = env_.groundMid;
        const sf::Color cBottom = shade(env_.groundDeep, 0.86f);
        body[static_cast<std::size_t>(i * 2)] = sf::Vertex(top, cTop);
        body[static_cast<std::size_t>(i * 2 + 1)] = sf::Vertex(sf::Vector2f(top.x, VIRTUAL_H + 40.0f), cBottom);
    }
    rt.draw(body);

    // 2) Topsoil crust ribbon.
    auto makeRibbon = [&](float thicknessM, sf::Color topColor, sf::Color bottomColor) {
        sf::VertexArray va(sf::TriangleStrip);
        va.resize(static_cast<std::size_t>(2 * (samples + 1)));
        for (int i = 0; i <= samples; ++i) {
            const float x = sampleX(i);
            const float h = heightAt(x);
            va[static_cast<std::size_t>(i * 2)] = sf::Vertex(p(x, h), topColor);
            va[static_cast<std::size_t>(i * 2 + 1)] = sf::Vertex(p(x, h - thicknessM), bottomColor);
        }
        return va;
    };
    rt.draw(makeRibbon(0.34f, env_.groundTop, env_.groundMid));
    rt.draw(makeRibbon(0.085f, env_.groundLine, env_.groundTop));

    // 3) Decorations from only the visible segments (culling via binary search).
    const int firstSeg = segmentAt(left);
    const int lastSeg = segmentAt(right);
    for (int si = firstSeg; si <= lastSeg && si < static_cast<int>(segments_.size()); ++si) {
        for (const Decoration& d : segments_[si].decorations)
            drawDecoration(rt, cam, d, time);
    }

    // 4) Finish gate when nearby.
    if (finishX_ + 6.0f > left && finishX_ - 6.0f < right)
        drawFinishGate(rt, cam, font, time);
}

} // namespace hca
