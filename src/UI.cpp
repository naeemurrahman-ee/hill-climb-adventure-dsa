#include "UI.h"

#include "VehicleArt.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace hca {
namespace {

// ---------------------------------------------------------------------------
// Palette & small vector helpers
// ---------------------------------------------------------------------------
const sf::Color kInk(24, 28, 46);
const sf::Color kText(246, 248, 255);
const sf::Color kMuted(172, 185, 214);
const sf::Color kAccent(255, 194, 66);
const sf::Color kGreen(84, 212, 140);
const sf::Color kRed(255, 104, 94);
const sf::Color kBlue(104, 190, 255);
const sf::Color kPanel(32, 38, 66, 244);

void fillCircle(sf::RenderTarget& rt, float cx, float cy, float r, sf::Color fill,
                sf::Color outline = sf::Color::Transparent, float thickness = 0.0f) {
    if (r <= 0.0f) return;
    sf::CircleShape c(r, 40);
    c.setOrigin(r, r);
    c.setPosition(cx, cy);
    c.setFillColor(fill);
    if (thickness > 0.0f) {
        c.setOutlineThickness(thickness);
        c.setOutlineColor(outline);
    }
    rt.draw(c);
}

void fillEllipse(sf::RenderTarget& rt, float cx, float cy, float rx, float ry, sf::Color fill, float rotationDeg = 0.0f) {
    sf::CircleShape c(1.0f, 32);
    c.setOrigin(1.0f, 1.0f);
    c.setScale(rx, ry);
    c.setPosition(cx, cy);
    c.setRotation(rotationDeg);
    c.setFillColor(fill);
    rt.draw(c);
}

void fillRing(sf::RenderTarget& rt, float cx, float cy, float r, float thickness, sf::Color color) {
    sf::CircleShape c(std::max(0.1f, r), 48);
    c.setOrigin(r, r);
    c.setPosition(cx, cy);
    c.setFillColor(sf::Color::Transparent);
    c.setOutlineThickness(thickness);
    c.setOutlineColor(color);
    rt.draw(c);
}

void thickLineQuad(sf::RenderTarget& rt, sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color) {
    sf::Vector2f d = b - a;
    const float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.01f) return;
    sf::RectangleShape r({len, thickness});
    r.setOrigin(0.0f, thickness * 0.5f);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180.0f / PI);
    r.setFillColor(color);
    rt.draw(r);
}

// Smooth sine-wave ridge (triangle strip) used by menu scenery and stage art.
void waveLayer(sf::RenderTarget& rt, float x0, float x1, float bottom, float baseY, float amp, float freq,
               float phase, float shift, sf::Color top, sf::Color bottomCol, float step = 24.0f) {
    sf::VertexArray strip(sf::TriangleStrip);
    const int count = static_cast<int>((x1 - x0) / step) + 2;
    for (int i = 0; i < count; ++i) {
        const float x = x0 + static_cast<float>(i) * step;
        const float u = (x + shift) * freq + phase;
        const float y = baseY + std::sin(u) * amp + std::sin(u * 2.17f + 1.3f) * amp * 0.34f +
                        std::sin(u * 0.47f + 0.4f) * amp * 0.55f;
        strip.append(sf::Vertex({x, y}, top));
        strip.append(sf::Vertex({x, bottom}, bottomCol));
    }
    rt.draw(strip);
}

void drawPineSilhouette(sf::RenderTarget& rt, float x, float baseY, float h, sf::Color color, float snow = 0.0f) {
    const float w = h * 0.36f;
    sf::RectangleShape trunk({std::max(2.0f, w * 0.16f), h * 0.26f});
    trunk.setPosition(x - trunk.getSize().x * 0.5f, baseY - h * 0.26f);
    trunk.setFillColor(shade(color, 0.62f));
    rt.draw(trunk);
    for (int k = 0; k < 3; ++k) {
        const float yb = baseY - h * 0.16f - k * h * 0.22f;
        const float yt = yb - h * (0.50f - k * 0.05f);
        const float hw = w * (1.0f - k * 0.22f);
        sf::ConvexShape tri;
        tri.setPointCount(3);
        tri.setPoint(0, {x - hw, yb});
        tri.setPoint(1, {x + hw, yb});
        tri.setPoint(2, {x, yt});
        tri.setFillColor(lerpColor(color, sf::Color::White, k * 0.08f));
        rt.draw(tri);
        if (snow > 0.0f) {
            sf::ConvexShape cap;
            cap.setPointCount(3);
            cap.setPoint(0, {x - hw * 0.46f, yb - (yb - yt) * 0.52f});
            cap.setPoint(1, {x + hw * 0.46f, yb - (yb - yt) * 0.52f});
            cap.setPoint(2, {x, yt});
            cap.setFillColor(withAlpha(sf::Color(255, 255, 255), static_cast<int>(235.0f * snow)));
            rt.draw(cap);
        }
    }
}

void drawBackdrop(sf::RenderTarget& rt, sf::Color accent, float time) {
    drawGradientRect(rt, {0.0f, 0.0f, VIRTUAL_W, VIRTUAL_H}, sf::Color(10, 15, 36), sf::Color(25, 36, 76));
    // Soft coloured glows drifting slowly behind the menu panels.
    const float drift = std::sin(time * 0.22f) * 36.0f;
    for (int i = 0; i < 5; ++i) {
        const float r = 260.0f - i * 36.0f;
        const float cx = 1080.0f + drift + i * 8.0f;
        const float cy = 130.0f - i * 7.0f;
        fillCircle(rt, cx, cy, r, withAlpha(accent, 9 + i * 3));
    }
    for (int i = 0; i < 4; ++i) {
        const float r = 300.0f - i * 46.0f;
        fillCircle(rt, 120.0f - drift * 0.6f, 670.0f + i * 9.0f, r, withAlpha(kBlue, 6 + i * 3));
    }
    // Subtle diagonal speed stripes.
    for (int i = 0; i < 12; ++i) {
        sf::RectangleShape stripe({2.0f, 900.0f});
        stripe.setOrigin(1.0f, 450.0f);
        stripe.setPosition(740.0f + i * 54.0f, 360.0f);
        stripe.setRotation(24.0f);
        stripe.setFillColor(sf::Color(255, 255, 255, i % 2 == 0 ? 6 : 3));
        rt.draw(stripe);
    }
    // Tiny decorative dots.
    for (int i = 0; i < 44; ++i) {
        const float x = hash01(static_cast<uint32_t>(i) * 97u + 13u) * VIRTUAL_W;
        const float y = hash01(static_cast<uint32_t>(i) * 57u + 71u) * VIRTUAL_H;
        const float tw = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(time * (0.7f + (i % 5) * 0.2f) + i));
        fillCircle(rt, x, y, 1.2f + (i % 3) * 0.7f, sf::Color(200, 220, 255, static_cast<int>(46.0f * tw)));
    }
}

} // namespace

// ===========================================================================
// Construction / frame lifecycle
// ===========================================================================
UI::UI(const sf::Font& font) : font_(font) {}

void UI::beginFrame(sf::RenderTarget& rt, const UiInput& input, float dt) {
    rt_ = &rt;
    input_ = input;
    dt_ = dt;
    time_ += dt;
    event_ = {ACT_None, -1};
    overButton_ = false;
    if (!input_.mouseDown) activeSlider_ = 0;
}

bool UI::hovered(const Rectf& r) const { return r.contains(input_.mouse.x, input_.mouse.y); }

// ===========================================================================
// Shared decorative helpers
// ===========================================================================
void UI::drawPanel(const Rectf& r, float radius, sf::Color fill, sf::Color outline, float outlineThickness) const {
    if (!rt_) return;
    drawRoundedRect(*rt_, sf::FloatRect(r.x, r.y + 8.0f, r.w, r.h), radius, sf::Color(0, 0, 0, 64));
    drawRoundedRect(*rt_, sf::FloatRect(r.x, r.y, r.w, r.h), radius, fill, outline, outlineThickness);
    // Soft top highlight line.
    if (r.w > radius * 2.0f + 8.0f) {
        sf::RectangleShape hl({r.w - radius * 2.0f, 1.5f});
        hl.setPosition(r.x + radius, r.y + 1.5f);
        hl.setFillColor(sf::Color(255, 255, 255, 24));
        rt_->draw(hl);
    }
}

void UI::drawCoin(float cx, float cy, float r) const {
    if (!rt_) return;
    fillCircle(*rt_, cx, cy + r * 0.10f, r, sf::Color(92, 54, 10, 120));
    fillCircle(*rt_, cx, cy, r, sf::Color(255, 186, 48));
    fillCircle(*rt_, cx, cy, r * 0.84f, sf::Color(255, 214, 92));
    fillRing(*rt_, cx, cy, r * 0.68f, std::max(1.2f, r * 0.12f), sf::Color(255, 240, 170, 190));
    // Small star emboss.
    sf::ConvexShape star;
    star.setPointCount(10);
    const float ro = r * 0.44f, ri = r * 0.19f;
    for (int i = 0; i < 10; ++i) {
        const float a = -PI * 0.5f + static_cast<float>(i) * PI / 5.0f;
        const float rr = (i % 2 == 0) ? ro : ri;
        star.setPoint(static_cast<std::size_t>(i), {cx + std::cos(a) * rr, cy + std::sin(a) * rr});
    }
    star.setFillColor(sf::Color(255, 250, 214, 235));
    rt_->draw(star);
    fillEllipse(*rt_, cx - r * 0.34f, cy - r * 0.40f, r * 0.28f, r * 0.13f, sf::Color(255, 255, 255, 150), -38.0f);
}

void UI::drawStarFan(float cx, float cy, float r, sf::Color color, float rotation) const {
    if (!rt_) return;
    sf::ConvexShape star;
    star.setPointCount(10);
    const float ro = r, ri = r * 0.44f;
    for (int i = 0; i < 10; ++i) {
        const float a = rotation + static_cast<float>(i) * PI / 5.0f;
        const float rr = (i % 2 == 0) ? ro : ri;
        star.setPoint(static_cast<std::size_t>(i), {cx + std::cos(a) * rr, cy + std::sin(a) * rr});
    }
    star.setFillColor(color);
    rt_->draw(star);
}

void UI::drawCheckMark(float cx, float cy, float r, sf::Color color, float thickness) const {
    if (!rt_) return;
    thickLineQuad(*rt_, {cx - r * 0.72f, cy + r * 0.04f}, {cx - r * 0.18f, cy + r * 0.58f}, thickness, color);
    thickLineQuad(*rt_, {cx - r * 0.18f, cy + r * 0.58f}, {cx + r * 0.84f, cy - r * 0.56f}, thickness, color);
}

void UI::drawIcon(int icon, float cx, float cy, float r, sf::Color color) const {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    switch (icon) {
    case ICON_Play: {
        sf::ConvexShape tri;
        tri.setPointCount(3);
        tri.setPoint(0, {cx - r * 0.52f, cy - r * 0.82f});
        tri.setPoint(1, {cx + r * 0.86f, cy});
        tri.setPoint(2, {cx - r * 0.52f, cy + r * 0.82f});
        tri.setFillColor(color);
        rt.draw(tri);
        break;
    }
    case ICON_Garage: {
        drawRoundedRect(rt, {cx - r * 0.95f, cy - r * 0.08f, r * 1.9f, r * 0.66f}, r * 0.22f, color);
        sf::ConvexShape roof;
        roof.setPointCount(4);
        roof.setPoint(0, {cx - r * 0.64f, cy - r * 0.05f});
        roof.setPoint(1, {cx - r * 0.38f, cy - r * 0.60f});
        roof.setPoint(2, {cx + r * 0.38f, cy - r * 0.60f});
        roof.setPoint(3, {cx + r * 0.64f, cy - r * 0.05f});
        roof.setFillColor(color);
        rt.draw(roof);
        fillCircle(rt, cx - r * 0.52f, cy + r * 0.62f, r * 0.27f, color);
        fillCircle(rt, cx + r * 0.52f, cy + r * 0.62f, r * 0.27f, color);
        fillCircle(rt, cx + r * 0.42f, cy + r * 0.12f, r * 0.13f, withAlpha(kInk, 200));
        break;
    }
    case ICON_Globe: {
        fillRing(rt, cx, cy, r * 0.88f, std::max(1.6f, r * 0.17f), color);
        sf::CircleShape meridian(r * 0.88f, 36);
        meridian.setOrigin(r * 0.88f, r * 0.88f);
        meridian.setPosition(cx, cy);
        meridian.setScale(0.46f, 1.0f);
        meridian.setFillColor(sf::Color::Transparent);
        meridian.setOutlineThickness(std::max(1.3f, r * 0.11f));
        meridian.setOutlineColor(color);
        rt.draw(meridian);
        thickLineQuad(rt, {cx - r * 0.84f, cy}, {cx + r * 0.84f, cy}, std::max(1.5f, r * 0.13f), color);
        thickLineQuad(rt, {cx - r * 0.62f, cy - r * 0.42f}, {cx + r * 0.62f, cy - r * 0.42f}, std::max(1.2f, r * 0.10f), color);
        thickLineQuad(rt, {cx - r * 0.62f, cy + r * 0.42f}, {cx + r * 0.62f, cy + r * 0.42f}, std::max(1.2f, r * 0.10f), color);
        break;
    }
    case ICON_Boost: {
        sf::ConvexShape bolt;
        bolt.setPointCount(7);
        bolt.setPoint(0, {cx + r * 0.22f, cy - r * 0.96f});
        bolt.setPoint(1, {cx - r * 0.62f, cy + r * 0.12f});
        bolt.setPoint(2, {cx - r * 0.08f, cy + r * 0.12f});
        bolt.setPoint(3, {cx - r * 0.28f, cy + r * 0.96f});
        bolt.setPoint(4, {cx + r * 0.64f, cy - r * 0.20f});
        bolt.setPoint(5, {cx + r * 0.10f, cy - r * 0.20f});
        bolt.setPoint(6, {cx + r * 0.32f, cy - r * 0.96f});
        bolt.setFillColor(color);
        rt.draw(bolt);
        break;
    }
    case ICON_Trophy: {
        // Handles first (behind cup).
        sf::CircleShape h1(r * 0.36f, 24), h2(r * 0.36f, 24);
        h1.setOrigin(r * 0.36f, r * 0.36f); h2.setOrigin(r * 0.36f, r * 0.36f);
        h1.setPosition(cx - r * 0.62f, cy - r * 0.34f); h2.setPosition(cx + r * 0.62f, cy - r * 0.34f);
        h1.setFillColor(sf::Color::Transparent); h2.setFillColor(sf::Color::Transparent);
        h1.setOutlineThickness(std::max(1.8f, r * 0.17f)); h2.setOutlineThickness(std::max(1.8f, r * 0.17f));
        h1.setOutlineColor(color); h2.setOutlineColor(color);
        rt.draw(h1); rt.draw(h2);
        drawRoundedRect(rt, {cx - r * 0.58f, cy - r * 0.82f, r * 1.16f, r * 0.92f}, r * 0.24f, color);
        sf::RectangleShape stem({r * 0.24f, r * 0.46f});
        stem.setPosition(cx - r * 0.12f, cy + r * 0.02f);
        stem.setFillColor(color);
        rt.draw(stem);
        drawRoundedRect(rt, {cx - r * 0.56f, cy + r * 0.42f, r * 1.12f, r * 0.30f}, r * 0.10f, color);
        drawRoundedRect(rt, {cx - r * 0.74f, cy + r * 0.72f, r * 1.48f, r * 0.24f}, r * 0.08f, color);
        break;
    }
    case ICON_Gear: {
        for (int i = 0; i < 8; ++i) {
            sf::RectangleShape tooth({r * 0.34f, r * 0.42f});
            tooth.setOrigin(r * 0.17f, r * 0.02f);
            tooth.setPosition(cx, cy);
            tooth.setRotation(static_cast<float>(i) * 45.0f);
            tooth.setFillColor(color);
            const float a = rad(static_cast<float>(i) * 45.0f);
            tooth.setPosition(cx + std::sin(a) * r * 0.76f, cy - std::cos(a) * r * 0.76f);
            rt.draw(tooth);
        }
        fillRing(rt, cx, cy, r * 0.60f, r * 0.34f, color);
        break;
    }
    case ICON_Exit: {
        // Door frame + arrow leaving to the right.
        drawRoundedRect(rt, {cx - r * 0.86f, cy - r * 0.84f, r * 0.62f, r * 1.68f}, r * 0.14f, color);
        drawRoundedRect(rt, {cx - r * 0.46f, cy - r * 0.84f, r * 0.88f, r * 0.26f}, r * 0.08f, color);
        drawRoundedRect(rt, {cx - r * 0.46f, cy + r * 0.58f, r * 0.88f, r * 0.26f}, r * 0.08f, color);
        thickLineQuad(rt, {cx - r * 0.02f, cy}, {cx + r * 0.74f, cy}, std::max(2.0f, r * 0.20f), color);
        sf::ConvexShape head;
        head.setPointCount(3);
        head.setPoint(0, {cx + r * 0.34f, cy - r * 0.46f});
        head.setPoint(1, {cx + r * 0.92f, cy});
        head.setPoint(2, {cx + r * 0.34f, cy + r * 0.46f});
        head.setFillColor(color);
        rt.draw(head);
        break;
    }
    case ICON_Pause: {
        drawRoundedRect(rt, {cx - r * 0.56f, cy - r * 0.72f, r * 0.38f, r * 1.44f}, r * 0.10f, color);
        drawRoundedRect(rt, {cx + r * 0.18f, cy - r * 0.72f, r * 0.38f, r * 1.44f}, r * 0.10f, color);
        break;
    }
    case ICON_Back: {
        thickLineQuad(rt, {cx - r * 0.40f, cy}, {cx + r * 0.76f, cy}, std::max(2.2f, r * 0.24f), color);
        sf::ConvexShape head;
        head.setPointCount(3);
        head.setPoint(0, {cx - r * 0.86f, cy});
        head.setPoint(1, {cx - r * 0.16f, cy - r * 0.62f});
        head.setPoint(2, {cx - r * 0.16f, cy + r * 0.62f});
        head.setFillColor(color);
        rt.draw(head);
        break;
    }
    case ICON_Coin:
        drawCoin(cx, cy, r * 0.92f);
        break;
    case ICON_Lock: {
        fillRing(rt, cx, cy - r * 0.22f, r * 0.48f, std::max(2.0f, r * 0.22f), color);
        drawRoundedRect(rt, {cx - r * 0.78f, cy - r * 0.16f, r * 1.56f, r * 1.06f}, r * 0.22f, color);
        fillCircle(rt, cx, cy + r * 0.26f, r * 0.16f, withAlpha(kInk, 210));
        sf::RectangleShape key({r * 0.12f, r * 0.30f});
        key.setOrigin(r * 0.06f, 0.0f);
        key.setPosition(cx, cy + r * 0.26f);
        key.setFillColor(withAlpha(kInk, 210));
        rt.draw(key);
        break;
    }
    case ICON_Star:
        drawStarFan(cx, cy, r, color);
        break;
    case ICON_Check:
        drawCheckMark(cx, cy, r, color, std::max(2.2f, r * 0.26f));
        break;
    case ICON_Flag: {
        thickLineQuad(rt, {cx - r * 0.58f, cy - r * 0.86f}, {cx - r * 0.58f, cy + r * 0.86f}, std::max(2.2f, r * 0.18f), color);
        // Waving pennant made of three overlapping quads.
        for (int k = 0; k < 3; ++k) {
            const float x0 = cx - r * 0.52f + k * r * 0.44f;
            const float yy = cy - r * 0.82f + k * r * 0.08f;
            sf::ConvexShape cell;
            cell.setPointCount(4);
            cell.setPoint(0, {x0, yy});
            cell.setPoint(1, {x0 + r * 0.50f, yy + r * 0.12f});
            cell.setPoint(2, {x0 + r * 0.50f, yy + r * 0.58f});
            cell.setPoint(3, {x0, yy + r * 0.46f});
            cell.setFillColor(k == 1 ? withAlpha(color, 210) : color);
            rt.draw(cell);
        }
        break;
    }
    case ICON_ArrowLeft:
    case ICON_ArrowRight: {
        const float dir = (icon == ICON_ArrowRight) ? 1.0f : -1.0f;
        thickLineQuad(rt, {cx - dir * r * 0.34f, cy}, {cx + dir * r * 0.34f, cy}, std::max(2.2f, r * 0.25f), color);
        sf::ConvexShape head;
        head.setPointCount(3);
        head.setPoint(0, {cx + dir * r * 0.88f, cy});
        head.setPoint(1, {cx + dir * r * 0.12f, cy - r * 0.64f});
        head.setPoint(2, {cx + dir * r * 0.12f, cy + r * 0.64f});
        head.setFillColor(color);
        rt.draw(head);
        break;
    }
    case ICON_Fuel: {
        drawRoundedRect(rt, {cx - r * 0.62f, cy - r * 0.60f, r * 1.12f, r * 1.52f}, r * 0.18f,
                        sf::Color::Transparent, color, std::max(2.0f, r * 0.20f));
        drawRoundedRect(rt, {cx - r * 0.44f, cy - r * 0.92f, r * 0.68f, r * 0.36f}, r * 0.10f, color);
        // Spout.
        thickLineQuad(rt, {cx + r * 0.52f, cy - r * 0.34f}, {cx + r * 0.86f, cy - r * 0.64f}, std::max(2.0f, r * 0.18f), color);
        thickLineQuad(rt, {cx + r * 0.86f, cy - r * 0.64f}, {cx + r * 0.86f, cy - r * 0.14f}, std::max(2.0f, r * 0.18f), color);
        // Droplet.
        sf::ConvexShape drop;
        drop.setPointCount(3);
        drop.setPoint(0, {cx - r * 0.06f, cy - r * 0.26f});
        drop.setPoint(1, {cx - r * 0.32f, cy + r * 0.28f});
        drop.setPoint(2, {cx + r * 0.20f, cy + r * 0.28f});
        drop.setFillColor(color);
        rt.draw(drop);
        fillCircle(rt, cx - r * 0.06f, cy + r * 0.34f, r * 0.28f, color);
        break;
    }
    default: break;
    }
}

void UI::drawIconBox(float cx, float cy, float size, int icon, sf::Color fill, sf::Color iconColor) const {
    drawRoundedRect(*rt_, {cx - size * 0.5f, cy - size * 0.5f, size, size}, size * 0.28f, fill);
    drawIcon(icon, cx, cy, size * 0.28f, iconColor);
}

void UI::drawChip(float x, float cy, const std::string& text, unsigned size, sf::Color fill, sf::Color textColor,
                  float padX, float height) const {
    const float w = textWidth(font_, text, size) + padX * 2.0f;
    drawRoundedRect(*rt_, {x, cy - height * 0.5f, w, height}, height * 0.5f, fill);
    textMid(x + w * 0.5f, cy, text, size, textColor);
}

void UI::textMid(float x, float cy, const std::string& text, unsigned size, sf::Color color, TextAlign align,
                 float outline, sf::Color outlineColor, bool shadow) const {
    if (!rt_ || text.empty()) return;
    sf::Text probe;
    probe.setFont(font_);
    probe.setString(text);
    probe.setCharacterSize(size);
    const sf::FloatRect b = probe.getLocalBounds();
    drawText(*rt_, font_, text, x, cy - b.height * 0.5f, size, color, align, outline, outlineColor, shadow);
}

void UI::drawWalletPill(const Rectf& r, int wallet) const {
    drawRoundedRect(*rt_, sf::FloatRect(r.x, r.y, r.w, r.h), r.h * 0.5f, sf::Color(20, 26, 50, 232),
                    sf::Color(255, 214, 110, 80), 2.0f);
    drawCoin(r.x + r.h * 0.5f, r.y + r.h * 0.5f, r.h * 0.30f);
    textMid(r.x + r.h * 0.92f, r.y + r.h * 0.5f, formatInt(wallet), static_cast<unsigned>(r.h * 0.46f), kText,
            TextAlign::Left);
    // Small "COINS" tag on the right when wide enough.
    if (r.w > 170.0f) {
        textMid(r.x + r.w - 16.0f, r.y + r.h * 0.5f, "COINS", 13, withAlpha(kAccent, 210), TextAlign::Right);
    }
}

void UI::drawTopBar(const std::string& title, const std::string& subtitle, int wallet, bool showBack, float time) {
    (void)time;
    // Soft gradient strip so titles stay legible over backdrop.
    drawGradientRect(*rt_, {0.0f, 0.0f, VIRTUAL_W, 92.0f}, sf::Color(8, 12, 30, 190), sf::Color(8, 12, 30, 0));
    float titleX = 42.0f;
    if (showBack) {
        iconButton({28.0f, 24.0f, 48.0f, 48.0f}, ICON_Back, ACT_Back, -1, 2);
        titleX = 92.0f;
    }
    drawText(*rt_, font_, title, titleX, 22.0f, 36, kText, TextAlign::Left, 0.0f, sf::Color::Transparent, true);
    drawText(*rt_, font_, subtitle, titleX + 2.0f, 62.0f, 15, withAlpha(kMuted, 230), TextAlign::Left);
    drawWalletPill({VIRTUAL_W - 36.0f - 238.0f, 24.0f, 238.0f, 48.0f}, wallet);
    // Thin accent line under title.
    sf::RectangleShape line({72.0f, 4.0f});
    line.setPosition(titleX + 2.0f, 84.0f);
    line.setFillColor(kAccent);
    rt_->draw(line);
}

// ===========================================================================
// Widget primitives
// ===========================================================================
namespace {
struct StyleLook { sf::Color fill, hover, text, outline; };
StyleLook lookFor(int style, bool enabled) {
    if (!enabled) return {sf::Color(66, 74, 98, 210), sf::Color(66, 74, 98, 210), sf::Color(150, 158, 180), sf::Color(255, 255, 255, 20)};
    switch (style) {
    case 0: return {sf::Color(255, 190, 62), sf::Color(255, 212, 104), sf::Color(38, 29, 22), sf::Color(255, 240, 180, 180)};
    case 3: return {sf::Color(64, 190, 124), sf::Color(84, 212, 144), sf::Color(10, 36, 24), sf::Color(190, 255, 220, 120)};
    case 4: return {sf::Color(214, 78, 78), sf::Color(236, 98, 96), sf::Color(255, 255, 255), sf::Color(255, 200, 200, 110)};
    case 2: return {sf::Color(255, 255, 255, 20), sf::Color(255, 255, 255, 42), sf::Color(246, 248, 255), sf::Color(255, 255, 255, 46)};
    default: return {sf::Color(58, 70, 104), sf::Color(78, 94, 138), sf::Color(246, 248, 255), sf::Color(255, 255, 255, 34)};
    }
}
} // namespace

bool UI::button(const Rectf& r, const std::string& label, int action, int payload, int style, bool enabled, int icon) {
    if (!rt_) return false;
    const bool hov = hovered(r);
    if (enabled && hov) overButton_ = true;
    const StyleLook look = lookFor(style, enabled);
    const bool pressed = enabled && hov && input_.mouseDown;
    const sf::Color fill = pressed ? shade(look.hover, 0.88f) : (hov && enabled ? look.hover : look.fill);
    const float lift = (hov && enabled && !pressed) ? -1.5f : 0.0f;
    const sf::FloatRect rr(r.x, r.y + lift, r.w, r.h);
    if (style == 0 && enabled) {
        // Warm glow under primary buttons.
        drawRoundedRect(*rt_, {rr.left - 2.0f, rr.top + 5.0f, rr.width + 4.0f, rr.height}, r.h * 0.32f, sf::Color(255, 170, 40, 60));
    }
    drawRoundedRect(*rt_, sf::FloatRect(rr.left, rr.top + 4.0f, rr.width, rr.height), std::min(16.0f, r.h * 0.32f), sf::Color(4, 6, 16, 90));
    drawRoundedRect(*rt_, rr, std::min(16.0f, r.h * 0.32f), fill, look.outline, 2.0f);
    // Gloss stripe on top half.
    drawRoundedRect(*rt_, sf::FloatRect(rr.left + 3.0f, rr.top + 3.0f, rr.width - 6.0f, rr.height * 0.42f),
                    std::min(12.0f, r.h * 0.24f), sf::Color(255, 255, 255, enabled ? 20 : 8));

    const unsigned size = static_cast<unsigned>(clampf(r.h * 0.40f, 15.0f, 26.0f));
    sf::Text probe;
    probe.setFont(font_);
    probe.setString(label);
    probe.setCharacterSize(size);
    const float tw = probe.getLocalBounds().width;
    float total = tw;
    const float iconR = std::min(r.h * 0.24f, 13.0f);
    const float gap = icon != ICON_None ? iconR * 0.9f + 9.0f : 0.0f;
    if (icon != ICON_None) total += iconR * 2.0f + gap;
    float startX = rr.left + (rr.width - total) * 0.5f;
    const float cy = rr.top + rr.height * 0.5f;
    if (icon != ICON_None) {
        drawIcon(icon, startX + iconR, cy, iconR, look.text);
        startX += iconR * 2.0f + gap;
    }
    textMid(startX, cy, label, size, look.text, TextAlign::Left);
    if (enabled && hov && input_.mousePressed) {
        event_ = {action, payload};
        return true;
    }
    return false;
}

bool UI::iconButton(const Rectf& r, int icon, int action, int payload, int style, bool enabled) {
    if (!rt_) return false;
    const bool hov = hovered(r);
    if (enabled && hov) overButton_ = true;
    const StyleLook look = lookFor(style, enabled);
    const sf::Color fill = (hov && enabled) ? look.hover : look.fill;
    drawRoundedRect(*rt_, {r.x, r.y + 3.0f, r.w, r.h}, std::min(14.0f, r.h * 0.3f), sf::Color(4, 6, 16, 80));
    drawRoundedRect(*rt_, sf::FloatRect(r.x, r.y, r.w, r.h), std::min(14.0f, r.h * 0.3f), fill, look.outline, 2.0f);
    drawIcon(icon, r.cx(), r.cy(), std::min(r.w, r.h) * 0.25f, look.text);
    if (enabled && hov && input_.mousePressed) {
        event_ = {action, payload};
        return true;
    }
    return false;
}

bool UI::slider(int id, const Rectf& r, float& value01, sf::Color fill) {
    if (!rt_) return false;
    bool changed = false;
    const Rectf hit = {r.x - 14.0f, r.y - 16.0f, r.w + 28.0f, r.h + 32.0f};
    if (input_.mousePressed && hit.contains(input_.mouse.x, input_.mouse.y)) activeSlider_ = id;
    if (activeSlider_ == id) {
        if (!input_.mouseDown) {
            activeSlider_ = 0;
        } else {
            const float t = clampf((input_.mouse.x - (r.x + 9.0f)) / std::max(1.0f, r.w - 18.0f), 0.0f, 1.0f);
            if (std::fabs(t - value01) > 0.0001f) { value01 = t; changed = true; }
        }
    }
    const float cy = r.cy();
    drawRoundedRect(*rt_, {r.x, cy - r.h * 0.5f, r.w, r.h}, r.h * 0.5f, sf::Color(14, 18, 38, 230), sf::Color(255, 255, 255, 26), 1.5f);
    const float knobX = r.x + 9.0f + (r.w - 18.0f) * clampf(value01, 0.0f, 1.0f);
    if (knobX > r.x + 10.0f)
        drawRoundedRect(*rt_, {r.x + 3.0f, cy - r.h * 0.5f + 3.0f, knobX - r.x - 3.0f, r.h - 6.0f}, (r.h - 6.0f) * 0.5f, fill);
    const bool hov = hit.contains(input_.mouse.x, input_.mouse.y) || activeSlider_ == id;
    fillCircle(*rt_, knobX, cy + 2.0f, 14.0f, sf::Color(0, 0, 0, 90));
    fillCircle(*rt_, knobX, cy, hov ? 14.5f : 13.0f, sf::Color(250, 252, 255), withAlpha(fill, 220), 3.0f);
    return changed;
}

void UI::drawToggle(const Rectf& r, bool on, int action, int payload, const std::string& label, const std::string& desc) {
    const bool hov = hovered(r);
    if (hov) overButton_ = true;
    drawRoundedRect(*rt_, {r.x, r.y, r.w, r.h}, 16.0f, hov ? sf::Color(48, 58, 94, 245) : sf::Color(38, 46, 78, 235),
                    sf::Color(255, 255, 255, 30), 1.5f);
    if (!label.empty()) {
        if (desc.empty()) textMid(r.x + 20.0f, r.cy(), label, 21, kText, TextAlign::Left);
        else {
            textMid(r.x + 20.0f, r.y + r.h * 0.34f, label, 21, kText, TextAlign::Left);
            textMid(r.x + 20.0f, r.y + r.h * 0.70f, desc, 14, withAlpha(kMuted, 230), TextAlign::Left);
        }
    }
    const float tw = 58.0f, th = 30.0f;
    const float tx = r.right() - tw - 18.0f, ty = r.cy() - th * 0.5f;
    drawRoundedRect(*rt_, {tx, ty, tw, th}, th * 0.5f, on ? sf::Color(70, 198, 130) : sf::Color(92, 102, 132),
                    sf::Color(255, 255, 255, 40), 1.5f);
    const float kx = on ? tx + tw - th * 0.5f : tx + th * 0.5f;
    fillCircle(*rt_, kx, ty + th * 0.5f + 1.0f, th * 0.40f, sf::Color(0, 0, 0, 60));
    fillCircle(*rt_, kx, ty + th * 0.5f, th * 0.40f, sf::Color(250, 252, 255));
    if (hov && input_.mousePressed) event_ = {action, payload};
}

void UI::drawStatBar(float x, float y, float w, const std::string& label, float value01, const std::string& valueText,
                     sf::Color fill) const {
    textMid(x, y + 8.0f, label, 14, withAlpha(kMuted, 235), TextAlign::Left);
    textMid(x + w, y + 8.0f, valueText, 15, kText, TextAlign::Right);
    const float barY = y + 22.0f, barH = 10.0f;
    drawRoundedRect(*rt_, {x, barY, w, barH}, barH * 0.5f, sf::Color(8, 12, 28, 210), sf::Color(255, 255, 255, 22), 1.0f);
    const float fw = (w - 4.0f) * clampf(value01, 0.0f, 1.0f);
    if (fw > 2.0f) {
        drawRoundedRect(*rt_, {x + 2.0f, barY + 2.0f, fw, barH - 4.0f}, (barH - 4.0f) * 0.5f, fill);
        drawRoundedRect(*rt_, {x + 4.0f, barY + 2.6f, std::max(0.0f, fw - 4.0f), (barH - 4.0f) * 0.42f}, 2.0f,
                        sf::Color(255, 255, 255, 54));
    }
}

// ===========================================================================
// Stage / landscape art
// ===========================================================================
void UI::drawStage(const sf::FloatRect& stage, const EnvironmentConfig& env, float time, float radius) const {
    if (!rt_ || stage.width < 10.0f || stage.height < 10.0f) return;
    sf::RenderTarget& rt = *rt_;
    const float L = stage.left, T = stage.top, W = stage.width, H = stage.height;
    const float R = stage.left + stage.width, B = stage.top + stage.height;
    drawRoundedRect(rt, {L, T + 8.0f, W, H}, radius, sf::Color(0, 0, 0, 76));
    drawRoundedRect(rt, stage, radius, env.skyTop);
    // Sky gradient inset so it stays clear of the rounded corners.
    const float ix = L + radius * 0.55f, iw = W - radius * 1.10f;
    drawGradientRect(rt, {ix, T + radius * 0.25f, iw, H * 0.55f}, env.skyTop, env.skyMid);
    drawGradientRect(rt, {ix, T + radius * 0.25f + H * 0.55f, iw, H * 0.45f - radius * 0.25f}, env.skyMid, env.skyBottom);
    // Side strips blend sky gradient.
    drawGradientRect(rt, {L + radius * 0.1f, T + radius * 0.55f, radius * 0.55f, H * 0.62f}, withAlpha(env.skyTop, 0), env.skyMid);
    drawGradientRect(rt, {R - radius * 0.65f, T + radius * 0.55f, radius * 0.55f, H * 0.62f}, withAlpha(env.skyTop, 0), env.skyMid);

    // Sun / moon glow.
    const float sunX = R - W * 0.18f, sunY = T + H * 0.25f;
    for (int i = 5; i >= 1; --i) {
        const float rr = 28.0f + i * 15.0f;
        fillCircle(rt, sunX, sunY, rr, withAlpha(env.sun, 11 + (5 - i) * 7));
    }
    fillCircle(rt, sunX, sunY, 27.0f, env.sun);
    fillCircle(rt, sunX - 7.0f, sunY - 7.0f, 14.0f, sf::Color(255, 255, 255, 54));

    // Drifting clouds (not on airless / volcanic worlds).
    if (!env.planet && !env.lava) {
        for (int i = 0; i < 4; ++i) {
            const float speed = 5.0f + i * 1.6f;
            const float cx = L + 40.0f + std::fmod(i * 173.0f + time * speed, std::max(40.0f, W - 60.0f));
            const float cy = T + 42.0f + (i % 3) * 27.0f;
            const float sc = 0.75f + (i % 2) * 0.35f;
            const sf::Color cc = withAlpha(env.cloud, 150);
            fillEllipse(rt, cx, cy + 6.0f * sc, 36.0f * sc, 11.0f * sc, withAlpha(lerpColor(env.cloud, env.skyMid, 0.42f), 130));
            fillEllipse(rt, cx - 18.0f * sc, cy, 22.0f * sc, 10.0f * sc, cc);
            fillEllipse(rt, cx + 12.0f * sc, cy - 4.0f * sc, 26.0f * sc, 13.0f * sc, cc);
            fillEllipse(rt, cx + 32.0f * sc, cy + 3.0f * sc, 18.0f * sc, 9.0f * sc, cc);
        }
    }

    const float x0 = L + 4.0f, x1 = R - 4.0f;
    const bool moon = env.planet, volcano = env.lava;
    // Distant ridges.
    const float farBase = T + H * (moon ? 0.54f : 0.58f);
    const sf::Color farCol = lerpColor(env.mountainFar, env.skyMid, volcano ? 0.10f : 0.24f);
    waveLayer(rt, x0, x1, B - 3.0f, farBase, H * 0.10f, moon ? 0.011f : 0.009f, 0.6f, time * 2.0f,
              farCol, lerpColor(env.mountainFar, env.skyBottom, 0.35f), 18.0f);
    // Mid ridges.
    const float midBase = T + H * (moon ? 0.68f : 0.71f);
    waveLayer(rt, x0, x1, B - 3.0f, midBase, H * 0.085f, 0.014f, 2.1f, time * 4.0f,
              env.mountainMid, lerpColor(env.mountainMid, env.mountainNear, 0.55f), 16.0f);
    // Bright snow caps / lighter crest accents on peaks.
    if (env.snowfall || env.aurora) {
        waveLayer(rt, x0, x1, B - 3.0f, midBase + H * 0.085f, H * 0.025f, 0.014f, 2.1f, time * 4.0f,
                  sf::Color(255, 255, 255, env.snowfall ? 170 : 60), withAlpha(env.mountainMid, 0), 16.0f);
    }
    // Lava horizon glow.
    if (volcano) {
        drawGradientRect(rt, {x0, T + H * 0.45f, x1 - x0, H * 0.55f}, sf::Color(255, 96, 36, 0), sf::Color(255, 112, 40, 78));
    }
    // Foreground hill.
    const float groundBase = B - H * 0.155f;
    const sf::Color groundNear = env.groundTop;
    const sf::Color groundBottom = env.groundMid;
    waveLayer(rt, x0, x1, B - 2.0f, groundBase, H * 0.052f, 0.017f, 4.4f, time * 7.0f,
              groundNear, groundBottom, 14.0f);
    // Darker rolling foreground lip for depth.
    waveLayer(rt, x0, x1, B - 2.0f, B - H * 0.085f, H * 0.035f, 0.022f, 1.2f, time * 10.0f,
              lerpColor(groundBottom, sf::Color(0, 0, 0), 0.10f), shade(env.groundMid, 0.72f), 14.0f);
    // Ground highlight line.
    waveLayer(rt, x0, x1, B - 2.0f, groundBase + 3.0f, H * 0.052f, 0.017f, 4.4f, time * 7.0f,
              withAlpha(env.groundLine, 170), withAlpha(env.groundLine, 0), 14.0f);

    // Trees / pines on the foreground for wooded or snowy worlds.
    if (env.leaves || env.snowfall) {
        const float snow = env.snowfall ? 0.85f : 0.0f;
        drawPineSilhouette(rt, L + W * 0.10f, B - H * 0.115f, H * 0.28f, env.mountainNear, snow);
        drawPineSilhouette(rt, L + W * 0.18f, B - H * 0.10f, H * 0.21f, shade(env.mountainNear, 0.9f), snow);
        drawPineSilhouette(rt, L + W * 0.90f, B - H * 0.10f, H * 0.25f, env.mountainNear, snow);
        drawPineSilhouette(rt, L + W * 0.82f, B - H * 0.12f, H * 0.19f, shade(env.mountainNear, 0.86f), snow);
    }
    // Bottom vignette for text readability when labels sit on the stage.
    drawGradientRect(rt, {x0, B - 54.0f, x1 - x0, 50.0f}, sf::Color(0, 0, 0, 0), sf::Color(0, 0, 0, 70));
    // Frame.
    drawRoundedRect(rt, stage, radius, sf::Color::Transparent, sf::Color(255, 255, 255, 52), 2.5f);
}

void UI::drawMiniLandscape(const sf::FloatRect& r, const EnvironmentConfig& env, float time) const {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    const float L = r.left, T = r.top, W = r.width, H = r.height;
    const float R = r.left + r.width, B = r.top + r.height;
    drawRoundedRect(rt, r, 16.0f, env.skyMid);
    const float ix = L + 8.0f, iw = W - 16.0f;
    drawGradientRect(rt, {ix, T + 5.0f, iw, H * 0.60f}, env.skyTop, env.skyMid);
    drawGradientRect(rt, {ix, T + 5.0f + H * 0.60f, iw, H * 0.40f - 5.0f}, env.skyMid, env.skyBottom);
    drawGradientRect(rt, {L + 2.0f, T + 14.0f, 8.0f, H * 0.55f}, withAlpha(env.skyTop, 80), withAlpha(env.skyMid, 0));
    drawGradientRect(rt, {R - 10.0f, T + 14.0f, 8.0f, H * 0.55f}, withAlpha(env.skyTop, 80), withAlpha(env.skyMid, 0));
    const float sx = R - W * 0.22f, sy = T + H * 0.30f;
    for (int i = 4; i >= 1; --i) fillCircle(rt, sx, sy, 14.0f + i * 7.0f, withAlpha(env.sun, 12 + (4 - i) * 8));
    fillCircle(rt, sx, sy, 12.0f, env.sun);
    if (env.stars) {
        for (int i = 0; i < 12; ++i) {
            const float x = L + 14.0f + hash01(static_cast<uint32_t>(i) * 37u + 5u) * (W - 28.0f);
            const float y = T + 10.0f + hash01(static_cast<uint32_t>(i) * 71u + 9u) * H * 0.42f;
            const float tw = 0.5f + 0.5f * std::sin(time * 1.8f + i * 1.7f);
            fillCircle(rt, x, y, 0.9f + (i % 3) * 0.35f, sf::Color(255, 255, 255, static_cast<int>(110.0f + 130.0f * tw)));
        }
    }
    const float x0 = L + 4.0f, x1 = R - 4.0f;
    waveLayer(rt, x0, x1, B - 2.0f, T + H * 0.60f, H * 0.13f, 0.020f, 0.4f, time * 2.5f,
              env.mountainFar, lerpColor(env.mountainFar, env.skyBottom, 0.4f), 12.0f);
    if (env.lava) drawGradientRect(rt, {x0, T + H * 0.5f, x1 - x0, H * 0.5f}, sf::Color(255, 90, 30, 0), sf::Color(255, 110, 36, 74));
    waveLayer(rt, x0, x1, B - 2.0f, T + H * 0.76f, H * 0.10f, 0.028f, 1.8f, time * 4.5f,
              env.mountainMid, env.mountainNear, 11.0f);
    waveLayer(rt, x0, x1, B - 2.0f, B - H * 0.17f, H * 0.055f, 0.036f, 3.6f, time * 6.5f,
              env.groundTop, env.groundMid, 11.0f);
    waveLayer(rt, x0, x1, B - 2.0f, B - H * 0.17f + 2.0f, H * 0.055f, 0.036f, 3.6f, time * 6.5f,
              withAlpha(env.groundLine, 150), withAlpha(env.groundLine, 0), 11.0f);
    if (env.mesas) {
        sf::ConvexShape mesa;
        mesa.setPointCount(4);
        mesa.setPoint(0, {L + W * 0.16f, B - H * 0.22f});
        mesa.setPoint(1, {L + W * 0.21f, B - H * 0.52f});
        mesa.setPoint(2, {L + W * 0.34f, B - H * 0.52f});
        mesa.setPoint(3, {L + W * 0.39f, B - H * 0.22f});
        mesa.setFillColor(withAlpha(env.mountainMid, 235));
        rt.draw(mesa);
    }
    if (env.leaves || env.snowfall) {
        const float snow = env.snowfall ? 0.85f : 0.0f;
        drawPineSilhouette(rt, L + W * 0.18f, B - H * 0.16f, H * 0.46f, env.mountainNear, snow);
        drawPineSilhouette(rt, L + W * 0.83f, B - H * 0.16f, H * 0.38f, shade(env.mountainNear, 0.9f), snow);
    }
    drawRoundedRect(rt, r, 16.0f, sf::Color::Transparent, sf::Color(255, 255, 255, 56), 2.0f);
}

void UI::drawVehicleOnStage(const sf::FloatRect& stage, const EnvironmentConfig& env, const VehicleConfig& cfg,
                            float pixelsPerMetre, float wheelSpin, float time, float groundOffset) const {
    (void)env;
    if (!rt_) return;
    float low = 0.0f;
    for (int i = 0; i < 2; ++i) low = std::max(low, -(cfg.wheelY[i] + cfg.wheelRadius[i]));
    const float ppm = pixelsPerMetre * clampf(cfg.previewScale, 0.7f, 1.2f);
    const float groundY = stage.top + stage.height - groundOffset;
    const float bodyY = groundY - low * ppm - 2.0f;
    const float bodyX = stage.left + stage.width * 0.5f;
    // Idle hover-bob.
    const float bob = std::sin(time * 2.1f) * 2.2f;
    fillEllipse(*rt_, bodyX, groundY + 4.0f, cfg.bodyHalfW * ppm * 1.18f, std::max(5.0f, ppm * 0.11f), sf::Color(0, 0, 0, 84));
    fillEllipse(*rt_, bodyX, groundY + 3.0f, cfg.bodyHalfW * ppm * 0.76f, std::max(3.0f, ppm * 0.06f), sf::Color(0, 0, 0, 70));
    VehicleArt::drawPreview(*rt_, cfg, {bodyX, bodyY + bob}, ppm, wheelSpin, time);
}

// ===========================================================================
// Main menu
// ===========================================================================
namespace {

void drawMenuScenery(sf::RenderTarget& rt, const EnvironmentConfig& env, float time) {
    const float W = VIRTUAL_W, H = VIRTUAL_H;
    drawGradientRect(rt, {0.0f, 0.0f, W, H * 0.56f}, env.skyTop, env.skyMid);
    drawGradientRect(rt, {0.0f, H * 0.56f, W, H * 0.44f}, env.skyMid, env.skyBottom);
    if (env.stars) {
        for (int i = 0; i < 110; ++i) {
            const float x = hash01(static_cast<uint32_t>(i) * 131u + 7u) * W;
            const float y = 6.0f + hash01(static_cast<uint32_t>(i) * 73u + 23u) * H * 0.62f;
            const float tw = 0.55f + 0.45f * std::sin(time * (0.9f + (i % 5) * 0.25f) + i * 1.3f);
            const float rr = 0.8f + (i % 4) * 0.45f;
            fillCircle(rt, x, y, rr, sf::Color(240, 246, 255, static_cast<int>(80.0f + 160.0f * tw)));
        }
    }
    // Sun / planet.
    const float sx = 968.0f, sy = 176.0f;
    for (int i = 7; i >= 1; --i) {
        const float rr = 54.0f + i * 30.0f;
        const int a = (env.lava || env.planet) ? (4 + (7 - i) * 2) : (8 + (7 - i) * 5);
        fillCircle(rt, sx, sy, rr, withAlpha(env.sun, a));
    }
    if (env.planet) {
        fillCircle(rt, sx, sy, 82.0f, sf::Color(60, 124, 226));
        fillCircle(rt, sx - 22.0f, sy - 22.0f, 34.0f, sf::Color(104, 196, 132, 200));
        fillCircle(rt, sx + 24.0f, sy + 14.0f, 30.0f, sf::Color(104, 196, 132, 190));
        fillCircle(rt, sx + 34.0f, sy - 26.0f, 18.0f, sf::Color(108, 198, 140, 180));
        fillCircle(rt, sx + 26.0f, sy + 18.0f, 82.0f, sf::Color(6, 10, 32, 76));
    } else {
        fillCircle(rt, sx, sy, 62.0f, env.sun);
        fillCircle(rt, sx - 18.0f, sy - 18.0f, 30.0f, sf::Color(255, 255, 255, 70));
    }
    // Soft clouds.
    if (!env.planet && !env.lava) {
        for (int i = 0; i < 6; ++i) {
            const float sc = 0.8f + (i % 3) * 0.36f;
            const float cx = std::fmod(120.0f + i * 265.0f + time * (5.0f + i * 1.8f), W + 340.0f) - 170.0f;
            const float cy = 96.0f + (i % 4) * 44.0f;
            const sf::Color cc = withAlpha(env.cloud, 108);
            fillEllipse(rt, cx, cy + 10.0f * sc, 78.0f * sc, 20.0f * sc, withAlpha(lerpColor(env.cloud, env.skyMid, 0.45f), 96));
            fillEllipse(rt, cx - 42.0f * sc, cy, 46.0f * sc, 23.0f * sc, cc);
            fillEllipse(rt, cx + 4.0f * sc, cy - 14.0f * sc, 58.0f * sc, 28.0f * sc, cc);
            fillEllipse(rt, cx + 50.0f * sc, cy + 2.0f * sc, 42.0f * sc, 21.0f * sc, cc);
        }
    }
    // Far mountain layers: parallax with clock drift.
    const float shift = std::fmod(time * 6.0f, 10.0f);
    const sf::Color farTop = lerpColor(env.mountainFar, env.skyMid, 0.16f);
    waveLayer(rt, -20.0f, W + 20.0f, H, 500.0f, 92.0f, 0.0052f, 0.4f, shift * 2.0f, farTop,
              lerpColor(env.mountainFar, env.skyBottom, 0.5f), 34.0f);
    // Distant snowy crest line.
    if (env.snowfall) {
        waveLayer(rt, -20.0f, W + 20.0f, H, 500.0f + 58.0f, 22.0f, 0.0052f, 0.4f, shift * 2.0f,
                  sf::Color(255, 255, 255, 110), sf::Color(255, 255, 255, 0), 34.0f);
    }
    // Mid ridge.
    waveLayer(rt, -20.0f, W + 20.0f, H, 566.0f, 74.0f, 0.0072f, 2.1f, shift * 5.0f, env.mountainMid,
              lerpColor(env.mountainMid, env.mountainNear, 0.62f), 26.0f);
    if (env.leaves) {
        for (int i = 0; i < 16; ++i) {
            const float x = 520.0f + i * 49.0f + std::sin(i * 3.7f) * 14.0f;
            drawPineSilhouette(rt, x, 600.0f + std::sin(i * 1.9f) * 8.0f, 52.0f + (i % 4) * 13.0f, env.mountainNear);
        }
    }
    // Mesas for the desert.
    if (env.mesas) {
        for (int i = 0; i < 3; ++i) {
            const float x = 560.0f + i * 290.0f;
            const float w = 180.0f + (i % 2) * 60.0f, h = 120.0f + (i % 3) * 44.0f, base = 586.0f;
            sf::ConvexShape mesa;
            mesa.setPointCount(8);
            mesa.setPoint(0, {x, base});
            mesa.setPoint(1, {x + 24.0f, base - h * 0.72f});
            mesa.setPoint(2, {x + 42.0f, base - h});
            mesa.setPoint(3, {x + w - 38.0f, base - h});
            mesa.setPoint(4, {x + w - 20.0f, base - h * 0.72f});
            mesa.setPoint(5, {x + w, base});
            mesa.setPoint(6, {x + w * 0.55f, base - 4.0f});
            mesa.setPoint(7, {x + w * 0.22f, base - 8.0f});
            mesa.setFillColor(withAlpha(lerpColor(env.mountainMid, env.mountainFar, 0.4f), 225));
            rt.draw(mesa);
            sf::RectangleShape cap({w - 82.0f, 6.0f});
            cap.setPosition(x + 43.0f, base - h + 2.0f);
            cap.setFillColor(withAlpha(lerpColor(env.mountainFar, sf::Color::White, 0.3f), 170));
            rt.draw(cap);
        }
    }
    if (env.lava) {
        drawGradientRect(rt, {0.0f, 470.0f, W, 250.0f}, sf::Color(255, 90, 30, 0), sf::Color(255, 104, 36, 96));
        // Volcano cone silhouette.
        sf::ConvexShape cone;
        cone.setPointCount(7);
        cone.setPoint(0, {660.0f, 610.0f});
        cone.setPoint(1, {820.0f, 420.0f});
        cone.setPoint(2, {880.0f, 340.0f});
        cone.setPoint(3, {930.0f, 338.0f});
        cone.setPoint(4, {1000.0f, 420.0f});
        cone.setPoint(5, {1160.0f, 606.0f});
        cone.setPoint(6, {910.0f, 590.0f});
        cone.setFillColor(withAlpha(lerpColor(env.mountainMid, env.mountainFar, 0.35f), 235));
        rt.draw(cone);
        sf::ConvexShape glow;
        glow.setPointCount(5);
        glow.setPoint(0, {874.0f, 340.0f});
        glow.setPoint(1, {892.0f, 322.0f + std::sin(time * 2.4f) * 4.0f});
        glow.setPoint(2, {934.0f, 326.0f});
        glow.setPoint(3, {936.0f, 340.0f});
        glow.setPoint(4, {900.0f, 350.0f});
        glow.setFillColor(sf::Color(255, 150, 62, 235));
        rt.draw(glow);
        for (int s = 0; s < 2; ++s) {
            const float sway = std::sin(time * 1.4f + s * 2.2f) * 10.0f;
            sf::VertexArray stream(sf::TriangleStrip);
            for (int i = 0; i <= 6; ++i) {
                const float t = static_cast<float>(i) / 6.0f;
                const float px = 888.0f + s * 34.0f + t * (s == 0 ? -70.0f : 92.0f) + sway * t * t;
                const float py = 342.0f + t * 170.0f;
                const float wdt = lerpf(6.0f, 1.5f, t);
                const sf::Color c = lerpColor(sf::Color(255, 236, 150), sf::Color(255, 88, 32), t);
                stream.append(sf::Vertex({px - wdt, py}, c));
                stream.append(sf::Vertex({px + wdt, py}, c));
            }
            rt.draw(stream);
        }
    }
    if (env.planet) {
        // Crater marks on the lunar horizon.
        for (int i = 0; i < 7; ++i) {
            const float x = 620.0f + i * 96.0f, y = 606.0f + (i % 3) * 18.0f;
            fillEllipse(rt, x, y, 26.0f + (i % 3) * 8.0f, 8.0f + (i % 2) * 2.0f, sf::Color(20, 24, 44, 70));
            fillEllipse(rt, x, y + 2.0f, 24.0f + (i % 3) * 8.0f, 6.5f + (i % 2) * 2.0f, sf::Color(8, 10, 24, 64));
        }
    }

    // Foreground ground hill that the hero vehicle sits on.
    waveLayer(rt, -30.0f, W + 30.0f, H, 584.0f, 34.0f, 0.0042f, 0.8f, 0.0f, env.groundTop, env.groundMid, 24.0f);
    waveLayer(rt, -30.0f, W + 30.0f, H, 584.0f + 2.0f, 34.0f, 0.0042f, 0.8f, 0.0f, withAlpha(env.groundLine, 170), withAlpha(env.groundLine, 0), 24.0f);
    waveLayer(rt, -30.0f, W + 30.0f, H, 660.0f, 24.0f, 0.006f, 2.4f, 0.0f, lerpColor(env.groundMid, sf::Color(0, 0, 0), 0.14f), shade(env.groundMid, 0.70f), 24.0f);

    // Foreground grassy tufts + trees silhouette on the right edge.
    if (env.leaves) {
        drawPineSilhouette(rt, 1218.0f, 640.0f, 164.0f, env.mountainNear);
        drawPineSilhouette(rt, 1150.0f, 656.0f, 108.0f, shade(env.mountainNear, 0.86f));
        drawPineSilhouette(rt, 660.0f, 646.0f, 86.0f, shade(env.mountainNear, 0.82f));
    } else if (env.snowfall) {
        drawPineSilhouette(rt, 1216.0f, 640.0f, 156.0f, env.mountainNear, 0.9f);
        drawPineSilhouette(rt, 1144.0f, 654.0f, 104.0f, shade(env.mountainNear, 0.88f), 0.9f);
    }

    // Weather particles.
    if (env.snowfall) {
        for (int i = 0; i < 64; ++i) {
            const float sx2 = hash01(static_cast<uint32_t>(i) * 41u + 3u) * W;
            const float baseY = hash01(static_cast<uint32_t>(i) * 67u + 19u) * H;
            const float yy = std::fmod(baseY + time * (22.0f + (i % 5) * 9.0f), H + 16.0f) - 8.0f;
            const float xx = sx2 + std::sin(time * 1.1f + i * 1.9f) * 18.0f;
            fillCircle(rt, xx, yy, 1.4f + (i % 4) * 0.75f, sf::Color(255, 255, 255, 130 + (i % 4) * 24));
        }
    } else if (env.embers) {
        for (int i = 0; i < 46; ++i) {
            const float bx = hash01(static_cast<uint32_t>(i) * 53u + 11u) * W;
            const float yy = H - std::fmod(hash01(static_cast<uint32_t>(i) * 29u + 5u) * H + time * (28.0f + (i % 6) * 13.0f), H + 30.0f);
            const float xx = bx + std::sin(time * 1.7f + i * 2.3f) * 22.0f;
            const int a = static_cast<int>(130.0f + 100.0f * std::sin(time * 5.5f + i * 1.7f));
            fillCircle(rt, xx, yy, 1.4f + (i % 3) * 0.9f, sf::Color(255, 156, 62, std::max(30, a)));
            if (i % 6 == 0) fillCircle(rt, xx, yy, 5.0f, sf::Color(255, 120, 42, 26));
        }
    } else if (env.leaves) {
        const sf::Color cols[] = {sf::Color(255, 196, 74), sf::Color(244, 138, 66), sf::Color(170, 214, 96), sf::Color(126, 188, 92)};
        for (int i = 0; i < 18; ++i) {
            const float bx = hash01(static_cast<uint32_t>(i) * 47u + 13u) * W;
            const float yy = std::fmod(hash01(static_cast<uint32_t>(i) * 31u + 7u) * H + time * (26.0f + (i % 4) * 10.0f), H + 30.0f) - 15.0f;
            const float xx = bx + std::sin(time * 0.9f + i * 1.4f) * 46.0f;
            fillEllipse(rt, xx, yy, 6.0f + (i % 3), 2.6f + (i % 2), withAlpha(cols[i % 4], 200), time * (80.0f + i * 17.0f));
        }
    } else {
        for (int i = 0; i < 26; ++i) {
            const float bx = hash01(static_cast<uint32_t>(i) * 59u + 9u) * W;
            const float yy = std::fmod(hash01(static_cast<uint32_t>(i) * 83u + 2u) * H + time * (8.0f + (i % 4) * 4.0f), H + 10.0f);
            const float xx = bx + std::sin(time * 0.7f + i) * 26.0f;
            fillCircle(rt, xx, H - yy, 1.2f + (i % 3) * 0.7f, sf::Color(255, 255, 255, 54 + (i % 4) * 18));
        }
    }
}

} // namespace

void UI::drawMainMenu(const GameManager& gm, float time, float pulse) {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    const EnvironmentConfig& env = gm.environment(gm.selectedEnvironment());
    const VehicleConfig& veh = gm.vehicle(gm.selectedVehicle());
    drawMenuScenery(rt, env, time);

    // Left navigation panel with a soft edge fade.
    drawRoundedRect(rt, {-60.0f, -40.0f, 548.0f, 800.0f}, 54.0f, sf::Color(12, 18, 42, 226));
    drawGradientRectH(rt, {486.0f, 0.0f, 76.0f, VIRTUAL_H}, sf::Color(12, 18, 42, 140), sf::Color(12, 18, 42, 0));
    sf::RectangleShape edge({4.0f, 520.0f});
    edge.setPosition(486.0f, 100.0f);
    edge.setFillColor(withAlpha(kAccent, 190));
    rt.draw(edge);

    // Logo lockup.
    drawRoundedRect(rt, {48.0f, 46.0f, 238.0f, 30.0f}, 15.0f, withAlpha(kAccent, 234));
    textMid(167.0f, 61.0f, "ORIGINAL PHYSICS RACER", 14, sf::Color(42, 30, 12), TextAlign::Center);
    drawText(rt, font_, "HILL CLIMB", 44.0f, 86.0f, 58, kText, TextAlign::Left, 2.5f, sf::Color(10, 14, 34, 220), true);
    drawText(rt, font_, "ADVENTURE", 44.0f, 142.0f, 66, kAccent, TextAlign::Left, 3.0f, sf::Color(62, 34, 8, 240), true);
    sf::RectangleShape underline({382.0f, 3.0f});
    underline.setPosition(48.0f, 218.0f);
    underline.setFillColor(sf::Color(255, 255, 255, 34));
    rt.draw(underline);

    // Bounce the primary Play button very slightly with the music pulse.
    const float playLift = -(1.0f + pulse * 2.2f);
    const float bx = 46.0f, bw = 392.0f, bh = 52.0f;
    float y = 238.0f;
    if (button({bx, y + playLift, bw, bh}, "PLAY", ACT_Play, -1, 0, true, ICON_Play)) {}
    y += 61.0f;
    if (button({bx, y, bw * 0.485f, bh}, "GARAGE", ACT_OpenGarage, -1, 1, true, ICON_Garage)) {}
    if (button({bx + bw * 0.515f, y, bw * 0.485f, bh}, "COURSES", ACT_OpenEnvironments, -1, 1, true, ICON_Globe)) {}
    y += 61.0f;
    if (button({bx, y, bw * 0.485f, bh}, "UPGRADES", ACT_OpenUpgrades, -1, 1, true, ICON_Boost)) {}
    if (button({bx + bw * 0.515f, y, bw * 0.485f, bh}, "RECORDS", ACT_OpenRecords, -1, 1, true, ICON_Trophy)) {}
    y += 61.0f;
    if (button({bx, y, bw * 0.485f, bh}, "SETTINGS", ACT_OpenSettings, -1, 1, true, ICON_Gear)) {}
    if (button({bx + bw * 0.515f, y, bw * 0.485f, bh}, "EXIT", ACT_Exit, -1, 2, true, ICON_Exit)) {}

    // Footer summary chips.
    const int unlockedEnvs = gm.unlockedEnvironmentCount();
    const int owned = gm.ownedVehicleCount();
    drawText(rt, font_, "PROFILE", 48.0f, 548.0f, 13, withAlpha(kMuted, 220), TextAlign::Left);
    drawRoundedRect(rt, {46.0f, 570.0f, 392.0f, 78.0f}, 18.0f, sf::Color(20, 27, 56, 210), sf::Color(255, 255, 255, 26), 1.5f);
    drawCoin(76.0f, 596.0f, 13.0f);
    textMid(98.0f, 596.0f, formatInt(gm.wallet()) + " coins", 19, kText, TextAlign::Left);
    textMid(76.0f, 626.0f, std::to_string(unlockedEnvs) + "/6 courses", 15, withAlpha(kMuted, 240), TextAlign::Left);
    textMid(414.0f, 626.0f, std::to_string(owned) + "/7 vehicles", 15, withAlpha(kMuted, 240), TextAlign::Right);
    textMid(412.0f, 596.0f, std::to_string(gm.totalRuns()) + " runs", 15, kAccent, TextAlign::Right);
    drawText(rt, font_, "v1.0  -  Original vector art + synth audio", 48.0f, 680.0f, 13, withAlpha(kMuted, 170), TextAlign::Left);

    // Top-right HUD bits.
    drawWalletPill({VIRTUAL_W - 36.0f - 226.0f, 24.0f, 226.0f, 46.0f}, gm.wallet());
    const std::string envName = env.name;
    const float envChipW = textWidth(font_, envName, 17) + 62.0f;
    drawRoundedRect(rt, {VIRTUAL_W - 36.0f - envChipW, 82.0f, envChipW, 38.0f}, 19.0f, sf::Color(14, 22, 46, 190),
                    withAlpha(env.accent, 150), 1.5f);
    drawIcon(ICON_Globe, VIRTUAL_W - 36.0f - envChipW + 23.0f, 101.0f, 11.0f, env.accent);
    textMid(VIRTUAL_W - 36.0f - envChipW + 44.0f, 101.0f, envName, 17, kText, TextAlign::Left);

    // Hero vehicle showcase on the right side.
    const float heroX = 880.0f;
    const float groundY = 612.0f;
    float low = 0.0f;
    for (int i = 0; i < 2; ++i) low = std::max(low, -(veh.wheelY[i] + veh.wheelRadius[i]));
    const float ppm = 76.0f * veh.previewScale;
    const float bob = std::sin(time * 1.8f) * 3.0f;
    fillEllipse(rt, heroX, groundY + 6.0f, 176.0f, 21.0f, sf::Color(0, 0, 0, 78));
    fillEllipse(rt, heroX, groundY + 4.0f, 110.0f, 11.0f, sf::Color(0, 0, 0, 70));
    VehicleArt::drawPreview(rt, veh, {heroX, groundY - low * ppm - 3.0f + bob}, ppm, time * 1.4f, time);

    // Vehicle name plate floating above the hero.
    const float plateW = 330.0f;
    const float plateX = heroX - plateW * 0.5f, plateY = 176.0f;
    drawRoundedRect(rt, {plateX, plateY, plateW, 78.0f}, 20.0f, sf::Color(14, 22, 46, 205), sf::Color(255, 255, 255, 32), 1.5f);
    drawRoundedRect(rt, {plateX + 16.0f, plateY + 15.0f, 6.0f, 48.0f}, 3.0f, kAccent);
    textMid(plateX + 34.0f, plateY + 28.0f, veh.name, 26, kText, TextAlign::Left);
    textMid(plateX + 34.0f, plateY + 56.0f, veh.tagline, 15, withAlpha(kMuted, 240), TextAlign::Left);

    // Small info cards.
    const float cardY = 640.0f;
    drawRoundedRect(rt, {606.0f, cardY, 250.0f, 50.0f}, 16.0f, sf::Color(12, 20, 42, 196), sf::Color(255, 255, 255, 26), 1.5f);
    drawIcon(ICON_Flag, 634.0f, cardY + 25.0f, 12.0f, env.accent);
    textMid(654.0f, cardY + 25.0f, "Best here: " + formatInt(gm.bestDistance(env.id)) + " m", 16, kText, TextAlign::Left);
    drawRoundedRect(rt, {870.0f, cardY, 368.0f, 50.0f}, 16.0f, sf::Color(12, 20, 42, 196), sf::Color(255, 255, 255, 26), 1.5f);
    drawIcon(ICON_Boost, 896.0f, cardY + 25.0f, 12.0f, kAccent);
    textMid(916.0f, cardY + 25.0f, "Drive: A / D or LEFT / RIGHT  -  Pedals on screen", 15, withAlpha(kMuted, 245), TextAlign::Left);

    // Title on the right, above the plate, gives balance to the composition.
    textMid(652.0f, 121.0f, "READY TO CLIMB?", 38, sf::Color(10, 24, 52, 190), TextAlign::Left);
}

// ===========================================================================
// Garage / vehicle select
// ===========================================================================
void UI::drawVehicleSelect(const GameManager& gm, float time, int focusVehicle, float wheelSpin) {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    const int focus = std::max(0, std::min(VEH_COUNT - 1, focusVehicle));
    const VehicleConfig& cfg = gm.vehicle(focus);
    const EnvironmentConfig& env = gm.environment(gm.selectedEnvironment());
    const bool owned = gm.isVehicleOwned(focus);
    const bool selected = gm.selectedVehicle() == focus;

    drawBackdrop(rt, kAccent, time);
    drawTopBar("GARAGE", "Pick your machine  -  " + std::to_string(gm.ownedVehicleCount()) + " / 7 owned", gm.wallet(), true, time);

    // ---- Showcase panel -----------------------------------------------------
    const Rectf left(40.0f, 102.0f, 764.0f, 584.0f);
    drawPanel(left, 26.0f, sf::Color(28, 34, 62, 242));
    const sf::FloatRect stage(58.0f, 120.0f, 728.0f, 328.0f);
    drawStage(stage, env, time, 20.0f);
    // Draw the focused vehicle large on the stage.
    drawVehicleOnStage(stage, env, cfg, 62.0f, wheelSpin, time, 74.0f);
    // Position counter chip.
    drawChip(stage.left + 16.0f, stage.top + 28.0f, std::to_string(focus + 1) + " / " + std::to_string(VEH_COUNT), 15,
             sf::Color(10, 16, 36, 196), kText, 14.0f, 28.0f);
    // Prev / next arrows.
    iconButton({stage.left + 14.0f, stage.top + stage.height * 0.5f - 27.0f, 42.0f, 54.0f}, ICON_ArrowLeft, ACT_PrevVehicle, -1, 2);
    iconButton({stage.left + stage.width - 56.0f, stage.top + stage.height * 0.5f - 27.0f, 42.0f, 54.0f}, ICON_ArrowRight, ACT_NextVehicle, -1, 2);

    // Vehicle title + status pill.
    drawText(rt, font_, cfg.name, 62.0f, 464.0f, 36, kText, TextAlign::Left, 0.0f, sf::Color::Transparent, true);
    drawText(rt, font_, cfg.tagline, 64.0f, 512.0f, 17, withAlpha(kMuted, 240), TextAlign::Left);
    const std::string status = selected ? "SELECTED" : (owned ? "OWNED" : "LOCKED");
    const sf::Color statusCol = selected ? kGreen : (owned ? kBlue : kAccent);
    const float sw = textWidth(font_, status, 15) + 40.0f;
    drawRoundedRect(rt, {left.right() - 60.0f - sw, 474.0f, sw, 30.0f}, 15.0f, withAlpha(statusCol, 40),
                    withAlpha(statusCol, 190), 1.5f);
    textMid(left.right() - 60.0f - sw + sw * 0.5f, 489.0f, status, 15, statusCol, TextAlign::Center);

    // Performance stats.
    drawText(rt, font_, "PERFORMANCE", 62.0f, 540.0f, 13, withAlpha(kMuted, 220), TextAlign::Left);
    const float a = cfg.engineTorque / std::max(1.0f, cfg.mass);
    drawStatBar(62.0f, 558.0f, 320.0f, "TOP SPEED", cfg.topSpeedKmh() / 125.0f,
                formatFloat(cfg.topSpeedKmh(), 0) + " km/h", kAccent);
    drawStatBar(62.0f, 606.0f, 320.0f, "GRIP", (cfg.grip - 0.9f) / 0.7f, formatFloat(cfg.grip, 2), kGreen);
    drawStatBar(416.0f, 558.0f, 322.0f, "ACCELERATION", (a - 1.15f) / 1.25f,
                formatFloat(clampf((a - 1.15f) / 1.25f, 0.0f, 1.0f) * 100.0f, 0) + "%", kBlue);
    drawStatBar(416.0f, 606.0f, 322.0f, "FUEL TANK", cfg.fuelCapacity / 140.0f, formatInt(static_cast<int>(cfg.fuelCapacity)) + " L", sf::Color(255, 142, 86));
    // Best-for footer line.
    drawRoundedRect(rt, {62.0f, 650.0f, 676.0f, 28.0f}, 14.0f, sf::Color(255, 255, 255, 12));
    drawIcon(ICON_Star, 80.0f, 664.0f, 8.0f, kAccent);
    textMid(96.0f, 664.0f, "STRENGTH: " + cfg.skill, 13, withAlpha(kMuted, 245), TextAlign::Left);

    // ---- Roster panel -------------------------------------------------------
    const Rectf right(820.0f, 102.0f, 420.0f, 584.0f);
    drawPanel(right, 26.0f, sf::Color(24, 30, 56, 244));
    drawText(rt, font_, "VEHICLE ROSTER", 842.0f, 122.0f, 19, kAccent, TextAlign::Left);
    textMid(1218.0f, 132.0f, "CLICK TO INSPECT", 12, withAlpha(kMuted, 200), TextAlign::Right);

    const float rowH = 54.0f, rowGap = 6.0f, rowY0 = 152.0f;
    for (std::size_t i = 0; i < gm.vehicleOrder().size(); ++i) {
        const int id = gm.vehicleOrder()[i];
        const VehicleConfig& v = gm.vehicle(id);
        const float y = rowY0 + static_cast<float>(i) * (rowH + rowGap);
        const Rectf rowR(834.0f, y, 392.0f, rowH);
        const bool hov = hovered(rowR);
        const bool foc = id == focus;
        const bool own = gm.isVehicleOwned(id);
        if (hov) overButton_ = true;
        drawRoundedRect(rt, {rowR.x, rowR.y + (hov ? 1.0f : 0.0f), rowR.w, rowR.h}, 14.0f,
                        foc ? sf::Color(62, 78, 126, 250) : (hov ? sf::Color(42, 52, 90, 242) : sf::Color(30, 37, 68, 225)),
                        foc ? withAlpha(kAccent, 235) : sf::Color(255, 255, 255, 24), foc ? 2.2f : 1.2f);
        // Colour swatch.
        drawRoundedRect(rt, {rowR.x + 12.0f, y + 10.0f, 36.0f, 34.0f}, 10.0f, v.primary);
        drawIcon(ICON_Garage, rowR.x + 30.0f, y + 27.0f, 9.5f, withAlpha(sf::Color(20, 22, 36), 220));
        if (foc) {
            sf::RectangleShape bar({4.0f, 30.0f});
            bar.setPosition(rowR.x + 4.0f, y + 12.0f);
            bar.setFillColor(kAccent);
            rt.draw(bar);
        }
        textMid(rowR.x + 60.0f, y + 19.0f, v.name, 18, own ? kText : withAlpha(kText, 220), TextAlign::Left);
        const std::string sub = own ? ("Owned  -  " + formatFloat(v.topSpeedKmh(), 0) + " km/h top speed")
                                    : ("Price  " + formatInt(v.price) + " coins");
        textMid(rowR.x + 60.0f, y + 39.0f, sub, 13, own ? withAlpha(kMuted, 225) : withAlpha(kAccent, 215), TextAlign::Left);
        if (gm.selectedVehicle() == id) {
            fillCircle(rt, rowR.right() - 28.0f, y + 27.0f, 11.0f, kGreen);
            drawCheckMark(rowR.right() - 28.0f, y + 27.0f, 7.0f, sf::Color(12, 42, 28), 2.6f);
        } else if (!own) {
            drawIcon(ICON_Lock, rowR.right() - 28.0f, y + 27.0f, 9.5f, withAlpha(kAccent, 210));
        } else {
            drawIcon(ICON_ArrowRight, rowR.right() - 28.0f, y + 27.0f, 8.5f, withAlpha(kMuted, 170));
        }
        if (hov && input_.mousePressed) event_ = {ACT_FocusVehicle, id};
    }

    // Action buttons.
    if (!owned) {
        const bool afford = gm.wallet() >= cfg.price;
        button({834.0f, 604.0f, 190.0f, 50.0f}, "BUY  " + formatInt(cfg.price), ACT_BuyVehicle, focus, 0, afford, ICON_Coin);
    } else {
        button({834.0f, 604.0f, 190.0f, 50.0f}, selected ? "SELECTED" : "SELECT", ACT_SelectVehicle, focus, selected ? 2 : 1, !selected,
               selected ? ICON_Check : ICON_None);
    }
    button({1036.0f, 604.0f, 190.0f, 50.0f}, "RACE", ACT_StartRace, focus, 3, owned, ICON_Play);
}

// ===========================================================================
// Upgrade shop
// ===========================================================================
void UI::drawUpgrades(const GameManager& gm, float time, int vehicleId, float wheelSpin) {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    const int vid = std::max(0, std::min(VEH_COUNT - 1, vehicleId));
    const VehicleConfig& cfg = gm.vehicle(vid);
    const EnvironmentConfig& env = gm.environment(gm.selectedEnvironment());
    const UpgradeLevels lv = gm.upgradesFor(vid);
    const bool owned = gm.isVehicleOwned(vid);
    const int levels[3] = {lv.engine, lv.suspension, lv.fuel};

    drawBackdrop(rt, kBlue, time);
    drawTopBar("UPGRADE SHOP", "Permanent performance parts for every ride", gm.wallet(), true, time);

    // ---- Vehicle preview panel ---------------------------------------------
    const Rectf left(40.0f, 102.0f, 500.0f, 584.0f);
    drawPanel(left, 26.0f, sf::Color(28, 34, 62, 242));
    const sf::FloatRect stage(56.0f, 118.0f, 468.0f, 314.0f);
    drawStage(stage, env, time, 20.0f);
    drawVehicleOnStage(stage, env, cfg, 44.0f, wheelSpin, time, 66.0f);
    iconButton({stage.left + 12.0f, stage.top + stage.height * 0.5f - 25.0f, 38.0f, 50.0f}, ICON_ArrowLeft, ACT_PrevVehicle, -1, 2);
    iconButton({stage.left + stage.width - 50.0f, stage.top + stage.height * 0.5f - 25.0f, 38.0f, 50.0f}, ICON_ArrowRight, ACT_NextVehicle, -1, 2);
    if (!owned) {
        drawRoundedRect(rt, {stage.left + 88.0f, stage.top + 14.0f, 292.0f, 30.0f}, 15.0f, sf::Color(120, 40, 40, 220),
                        sf::Color(255, 150, 140, 180), 1.5f);
        textMid(stage.left + 234.0f, stage.top + 29.0f, "BUY THIS VEHICLE IN THE GARAGE", 13, kText);
    }
    drawText(rt, font_, cfg.name, 60.0f, 448.0f, 32, kText, TextAlign::Left, 0.0f, sf::Color::Transparent, true);
    drawText(rt, font_, cfg.tagline, 62.0f, 492.0f, 15, withAlpha(kMuted, 240), TextAlign::Left);

    // Level pills.
    const char* names[3] = {"ENGINE", "SUSPENSION", "FUEL"};
    const sf::Color statCols[3] = {kAccent, kBlue, kGreen};
    float px = 62.0f;
    for (int t = 0; t < 3; ++t) {
        const std::string label = std::string(names[t]) + "  LV " + std::to_string(levels[t]);
        const float w = textWidth(font_, label, 13) + 26.0f;
        drawRoundedRect(rt, {px, 526.0f, w, 28.0f}, 14.0f, withAlpha(statCols[t], 36), withAlpha(statCols[t], 150), 1.2f);
        textMid(px + w * 0.5f, 540.0f, label, 13, statCols[t]);
        px += w + 8.0f;
    }

    // Tuned stats.
    drawRoundedRect(rt, {60.0f, 572.0f, 460.0f, 92.0f}, 16.0f, sf::Color(16, 22, 46, 200), sf::Color(255, 255, 255, 22), 1.2f);
    const float topKmh = cfg.maxSpeed * (1.0f + 0.055f * levels[0]) * 3.6f;
    const float torque = cfg.engineTorque * (1.0f + 0.16f * levels[0]);
    const float tank = cfg.fuelCapacity * (1.0f + 0.12f * levels[2]);
    struct Mini { float x; const char* label; std::string value; };
    const Mini minis[3] = {{84.0f, "TOP SPEED", formatFloat(topKmh, 0) + " km/h"},
                           {242.0f, "TORQUE", formatFloat(torque, 0) + " Nm"},
                           {394.0f, "FUEL TANK", formatFloat(tank, 0) + " L"}};
    for (const Mini& m : minis) {
        textMid(m.x, 594.0f, m.label, 12, withAlpha(kMuted, 220), TextAlign::Left);
        textMid(m.x, 626.0f, m.value, 23, kText, TextAlign::Left);
    }

    // ---- Upgrade cards ------------------------------------------------------
    const Rectf right(560.0f, 102.0f, 680.0f, 584.0f);
    drawPanel(right, 26.0f, sf::Color(24, 30, 56, 244));
    drawText(rt, font_, "PERFORMANCE LAB", 584.0f, 120.0f, 19, kAccent, TextAlign::Left);
    textMid(1214.0f, 130.0f, "MAX LEVEL 5", 12, withAlpha(kMuted, 200), TextAlign::Right);

    const char* titles[3] = {"Engine", "Suspension", "Fuel System"};
    const char* descs[3] = {"More punch out of corners and a higher top speed.",
                            "Firmer springs, stronger damping and longer travel.",
                            "A larger tank keeps the expedition rolling for longer."};
    const int icons[3] = {ICON_Boost, ICON_Gear, ICON_Fuel};
    for (int t = 0; t < 3; ++t) {
        const float y = 174.0f + t * 150.0f;
        const float x = 582.0f, w = 636.0f, h = 136.0f;
        const int level = levels[t];
        const bool maxed = level >= gm.maxUpgradeLevel();
        const int cost = gm.upgradeCost(vid, static_cast<UpgradeType>(t));
        const float mult = 1.0f + 0.16f * level; // informational, matches Vehicle tuning where relevant
        (void)mult;
        drawRoundedRect(rt, {x, y + 4.0f, w, h}, 20.0f, sf::Color(0, 0, 0, 52));
        drawRoundedRect(rt, {x, y, w, h}, 20.0f, maxed ? sf::Color(32, 48, 58, 244) : sf::Color(32, 40, 72, 238),
                        maxed ? withAlpha(kGreen, 130) : sf::Color(255, 255, 255, 28), 1.5f);
        drawRoundedRect(rt, {x + 1.5f, y + 1.5f, 5.0f, h - 3.0f}, 2.5f, statCols[t]);
        drawIconBox(x + 48.0f, y + 46.0f, 56.0f, icons[t], withAlpha(statCols[t], 46), statCols[t]);

        drawText(rt, font_, titles[t], x + 92.0f, y + 16.0f, 23, kText, TextAlign::Left);
        drawText(rt, font_, descs[t], x + 92.0f, y + 48.0f, 14, withAlpha(kMuted, 235), TextAlign::Left);

        std::string effect;
        if (t == 0) effect = "Torque +16% / lv  |  Top speed +5.5% / lv";
        else if (t == 1) effect = "Stiffness +6% / lv  |  Damping +12% / lv";
        else effect = "Capacity +12% / lv  (" + formatFloat(tank, 0) + " L total)";
        textMid(x + 92.0f, y + 77.0f, effect, 13, withAlpha(statCols[t], 235), TextAlign::Left);

        // Level pips.
        for (int p = 0; p < 5; ++p) {
            const sf::Color c = p < level ? statCols[t] : sf::Color(255, 255, 255, 26);
            drawRoundedRect(rt, {x + 92.0f + p * 30.0f, y + 102.0f, 22.0f, 10.0f}, 5.0f, c);
        }
        textMid(x + 92.0f + 5 * 30.0f + 6.0f, y + 107.0f, "LV " + std::to_string(level) + " / 5", 14,
                withAlpha(kMuted, 240), TextAlign::Left);

        // Buy button.
        const bool afford = gm.wallet() >= cost;
        const bool canBuy = owned && !maxed && afford;
        if (maxed) button({x + w - 154.0f, y + 62.0f, 132.0f, 46.0f}, "MAXED", ACT_Upgrade, t, 3, false, ICON_Check);
        else if (!owned) button({x + w - 154.0f, y + 62.0f, 132.0f, 46.0f}, "LOCKED", ACT_Upgrade, t, 1, false, ICON_Lock);
        else button({x + w - 154.0f, y + 62.0f, 132.0f, 46.0f}, formatInt(cost), ACT_Upgrade, t, 0, canBuy, ICON_Coin);
    }
    textMid(900.0f, 654.0f, "Upgrades are permanent and apply to every race with this vehicle.", 13, withAlpha(kMuted, 200), TextAlign::Center);
}

// ===========================================================================
// Environment map (progression graph)
// ===========================================================================
namespace {
void drawGraphEdge(sf::RenderTarget& rt, sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color,
                   float radiusA, float radiusB) {
    sf::Vector2f d = b - a;
    const float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 1.0f) return;
    const sf::Vector2f u = d / len;
    const sf::Vector2f p0 = a + u * (radiusA + 6.0f);
    const sf::Vector2f p1 = b - u * (radiusB + 10.0f);
    if ((p1 - p0).x * u.x + (p1 - p0).y * u.y <= 2.0f) return;
    thickLineQuad(rt, p0, p1, thickness, color);
    // Arrow head at destination.
    const sf::Vector2f n(-u.y, u.x);
    sf::ConvexShape head;
    head.setPointCount(3);
    head.setPoint(0, p1 + u * 12.0f);
    head.setPoint(1, p1 - u * 3.0f + n * 8.0f);
    head.setPoint(2, p1 - u * 3.0f - n * 8.0f);
    head.setFillColor(color);
    rt.draw(head);
}
} // namespace

void UI::drawEnvironmentSelect(const GameManager& gm, float time, float pulse, int focusEnv) {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    drawBackdrop(rt, kGreen, time);
    drawTopBar("EXPEDITION MAP", "Follow routes and unlock new worlds with coins", gm.wallet(), true, time);

    // Node positions for each environment (absolute virtual pixels).
    struct Node { float x, y; };
    const Node nodes[ENV_COUNT] = {{192.0f, 408.0f}, {378.0f, 262.0f}, {378.0f, 548.0f},
                                   {566.0f, 400.0f}, {694.0f, 242.0f}, {694.0f, 546.0f}};
    const float NR = 37.0f;

    // ---- Map panel ----------------------------------------------------------
    const Rectf mapPanel(40.0f, 102.0f, 760.0f, 584.0f);
    drawPanel(mapPanel, 26.0f, sf::Color(24, 32, 60, 244));
    drawText(rt, font_, "PROGRESSION GRAPH", 64.0f, 122.0f, 18, kAccent, TextAlign::Left);
    textMid(778.0f, 132.0f, "BFS SHORTEST ROUTES", 12, withAlpha(kMuted, 190), TextAlign::Right);
    // Faint grid dots inside map.
    for (int gy = 0; gy < 12; ++gy) {
        for (int gx = 0; gx < 22; ++gx) {
            if ((gx + gy) % 2 == 0) fillCircle(rt, 74.0f + gx * 33.0f, 166.0f + gy * 39.0f, 1.1f, sf::Color(255, 255, 255, 16));
        }
    }
    // Map outline plate.
    drawRoundedRect(rt, {56.0f, 152.0f, 728.0f, 486.0f}, 20.0f, sf::Color(13, 19, 40, 150), sf::Color(255, 255, 255, 18), 1.2f);
    for (int i = 0; i < 28; ++i) {
        const float x = 78.0f + hash01(static_cast<uint32_t>(i) * 61u + 3u) * 684.0f;
        const float y = 172.0f + hash01(static_cast<uint32_t>(i) * 43u + 17u) * 440.0f;
        fillCircle(rt, x, y, 1.0f + (i % 3) * 0.6f, sf::Color(190, 210, 255, 38));
    }

    // Highlighted route to the focused node: draw edges by unlock state.
    auto edgeStatus = [&](int u, int v) {
        // 0 locked, 1 unlockable, 2 open
        if (gm.isEnvironmentUnlocked(v)) return 2;
        if (gm.isEnvironmentUnlocked(u)) {
            std::string reason;
            if (gm.canUnlockEnvironment(v, &reason)) return 1;
            return 0;
        }
        return 0;
    };
    // Draw locked edges first, then unlockable, then open so active routes stay on top.
    for (int pass = 0; pass < 3; ++pass) {
        for (int u = 0; u < gm.progressionGraph().nodeCount(); ++u) {
            const auto& nb = gm.progressionGraph().neighbors(u);
            for (int v : nb) {
                const int st = edgeStatus(u, v);
                if (st != pass) continue;
                const sf::Color col = st == 2 ? withAlpha(kGreen, 210) : (st == 1 ? withAlpha(kAccent, 215) : sf::Color(255, 255, 255, 52));
                drawGraphEdge(rt, {nodes[u].x, nodes[u].y}, {nodes[v].x, nodes[v].y}, st == 0 ? 3.0f : 5.0f, col, NR, NR);
            }
        }
    }

    // Nodes + labels.
    for (int id : gm.environmentOrder()) {
        const EnvironmentConfig& env = gm.environment(id);
        const float nx = nodes[id].x, ny = nodes[id].y;
        const bool unlocked = gm.isEnvironmentUnlocked(id);
        const bool selected = gm.selectedEnvironment() == id;
        const Rectf hit(nx - NR - 6.0f, ny - NR - 6.0f, NR * 2.0f + 12.0f, NR * 2.0f + 12.0f);
        const bool hov = hovered(hit);
        if (hov) overButton_ = true;

        // Hover / selected pulse ring.
        const float ringR = NR + (selected ? 8.0f : 5.0f) + std::sin(time * 3.0f + id) * 2.0f;
        if (selected) fillRing(rt, nx, ny, ringR, 3.0f, withAlpha(env.uiAccent, 220));
        else if (hov) fillRing(rt, nx, ny, NR + 6.0f, 2.5f, sf::Color(255, 255, 255, 150));
        fillCircle(rt, nx, ny + 5.0f, NR + 2.0f, sf::Color(0, 0, 0, 82));
        fillCircle(rt, nx, ny, NR, unlocked ? sf::Color(30, 40, 74, 250) : sf::Color(40, 46, 70, 245),
                   unlocked ? withAlpha(env.uiAccent, 245) : sf::Color(150, 158, 184, 110), unlocked ? 4.0f : 2.5f);
        // Planet-like inner disc tinted by the environment palette.
        fillCircle(rt, nx, ny, NR - 11.0f, unlocked ? env.groundTop : sf::Color(66, 72, 96));
        fillEllipse(rt, nx - 6.0f, ny - 8.0f, 10.0f, 5.0f, sf::Color(255, 255, 255, 46), -32.0f);
        if (unlocked) drawIcon(selected ? ICON_Check : ICON_Flag, nx, ny, 11.0f, sf::Color(22, 26, 46));
        else drawIcon(ICON_Lock, nx, ny, 11.0f, withAlpha(kMuted, 220));
        // Index tag.
        fillCircle(rt, nx - NR * 0.72f, ny - NR * 0.72f, 11.0f, sf::Color(14, 20, 42, 250), withAlpha(kAccent, 150), 1.5f);
        textMid(nx - NR * 0.72f, ny - NR * 0.72f, std::to_string(id + 1), 12, kAccent);

        // Name pill under node.
        const float lw = textWidth(font_, env.name, 15) + 20.0f;
        const float ly = ny + NR + 11.0f;
        drawRoundedRect(rt, {nx - lw * 0.5f, ly, lw, 25.0f}, 12.5f, sf::Color(13, 19, 40, 215),
                        selected ? withAlpha(env.uiAccent, 190) : sf::Color(255, 255, 255, 24), selected ? 1.6f : 1.0f);
        textMid(nx, ly + 12.5f, env.name, 15, unlocked ? kText : withAlpha(kMuted, 215));

        if (hov && input_.mousePressed) event_ = {ACT_FocusEnvironment, id};
    }

    // Legend.
    const float legY = 660.0f;
    drawRoundedRect(rt, {64.0f, legY - 13.0f, 176.0f, 5.0f}, 2.5f, withAlpha(kGreen, 220));
    textMid(250.0f, legY - 10.0f, "Unlocked route", 13, withAlpha(kMuted, 235), TextAlign::Left);
    drawRoundedRect(rt, {394.0f, legY - 13.0f, 176.0f, 5.0f}, 2.5f, withAlpha(kAccent, 220));
    textMid(580.0f, legY - 10.0f, "Ready to unlock", 13, withAlpha(kMuted, 235), TextAlign::Left);
    drawRoundedRect(rt, {706.0f, legY - 13.0f, 26.0f, 5.0f}, 2.5f, sf::Color(255, 255, 255, 70));
    textMid(742.0f, legY - 10.0f, "Locked", 13, withAlpha(kMuted, 235), TextAlign::Left);

    // ---- Detail panel -------------------------------------------------------
    const int focusId = std::max(0, std::min(ENV_COUNT - 1, focusEnv));
    const EnvironmentConfig& env = gm.environment(focusId);
    const bool unlocked = gm.isEnvironmentUnlocked(focusId);

    const Rectf detail(820.0f, 102.0f, 420.0f, 584.0f);
    drawPanel(detail, 26.0f, sf::Color(24, 30, 56, 246));
    drawMiniLandscape({838.0f, 118.0f, 384.0f, 148.0f}, env, time);
    drawText(rt, font_, env.name, 838.0f, 276.0f, 28, kText, TextAlign::Left, 0.0f, sf::Color::Transparent, true);
    drawText(rt, font_, env.tagline, 840.0f, 314.0f, 14, env.uiAccent, TextAlign::Left);
    drawWrappedText(rt, font_, env.description, 840.0f, 340.0f, 382.0f, 14, withAlpha(kMuted, 240), 1.22f, TextAlign::Left);

    // Feature chips.
    std::string tag1 = "Sunny hills";
    if (env.planet) tag1 = "Low gravity";
    else if (env.lava) tag1 = "Volcanic";
    else if (env.snowfall) tag1 = "Snow + aurora";
    else if (env.leaves) tag1 = "Deep forest";
    else if (env.mesas) tag1 = "Desert mesas";
    const std::string tags[3] = {tag1, formatFloat(std::fabs(env.gravity) / 9.8f, 2) + " G", formatInt(static_cast<int>(env.length)) + " m"};
    float tx = 840.0f;
    for (int i = 0; i < 3; ++i) {
        const float w = textWidth(font_, tags[i], 13) + 24.0f;
        drawRoundedRect(rt, {tx, 414.0f, w, 26.0f}, 13.0f, withAlpha(env.uiAccent, 30), withAlpha(env.uiAccent, 110), 1.0f);
        textMid(tx + w * 0.5f, 427.0f, tags[i], 13, lerpColor(env.uiAccent, sf::Color::White, 0.35f));
        tx += w + 8.0f;
    }
    sf::RectangleShape div({384.0f, 1.5f});
    div.setPosition(838.0f, 452.0f);
    div.setFillColor(sf::Color(255, 255, 255, 24));
    rt.draw(div);

    textMid(840.0f, 472.0f, "BEST DISTANCE", 11, withAlpha(kMuted, 210), TextAlign::Left);
    textMid(840.0f, 494.0f, formatInt(gm.bestDistance(focusId)) + " m", 19, kText, TextAlign::Left);
    textMid(1222.0f, 472.0f, "BEST REWARD", 11, withAlpha(kMuted, 210), TextAlign::Right);
    int bestReward = 0;
    for (const auto& e : gm.leaderboard()) if (e.environment == focusId) { bestReward = std::max(bestReward, e.coins); }
    textMid(1222.0f, 494.0f, formatInt(bestReward), 19, kAccent, TextAlign::Right);

    // Linear search for the selected course inside its (small) route list so
    // the panel can show how many hops it sits from Clover Hills.
    const dsa::DynamicArray<int> route = gm.routeToEnvironment(focusId);
    const int hopIndex = dsa::linearFind(route, [focusId](int id) { return id == focusId; });
    const std::string routeLabel = hopIndex > 0
                                       ? ("ROUTE  -  " + std::to_string(hopIndex) + (hopIndex == 1 ? " LEG FROM CLOVER HILLS" : " LEGS FROM CLOVER HILLS"))
                                       : "ROUTE";
    textMid(840.0f, 524.0f, routeLabel, 11, withAlpha(kMuted, 210), TextAlign::Left);
    std::string routeText;
    for (int i = 0; i < static_cast<int>(route.size()); ++i) {
        if (i > 0) routeText += "  >  ";
        routeText += gm.environment(route[i]).name;
    }
    if (routeText.empty()) routeText = env.name;
    drawWrappedText(rt, font_, routeText, 840.0f, 540.0f, 382.0f, 13, withAlpha(kText, 225), 1.2f, TextAlign::Left);

    // Action area.
    std::string statusText;
    sf::Color statusCol = withAlpha(kMuted, 230);
    if (unlocked) {
        statusText = (gm.selectedEnvironment() == focusId) ? "Selected  -  ready on the starting grid" : "Unlocked and ready to race";
        statusCol = withAlpha(kGreen, 235);
    } else {
        std::string reason;
        if (!gm.canUnlockEnvironment(focusId, &reason)) {
            statusText = reason.empty() ? "Locked" : reason;
            statusCol = withAlpha(kRed, 220);
        } else {
            statusText = "Route open  -  unlock for " + formatInt(env.unlockCost) + " coins";
            statusCol = withAlpha(kAccent, 235);
        }
    }
    textMid(1030.0f, 582.0f, statusText, 14, statusCol, TextAlign::Center);
    if (unlocked) {
        button({838.0f, 612.0f, 384.0f, 52.0f}, "RACE THIS COURSE", ACT_StartRace, focusId, 3, true, ICON_Play);
    } else {
        std::string reason;
        const bool can = gm.canUnlockEnvironment(focusId, &reason);
        button({838.0f, 612.0f, 384.0f, 52.0f}, "UNLOCK  " + formatInt(env.unlockCost), ACT_BuyEnvironment, focusId, 0, can, ICON_Coin);
    }
    (void)pulse;
}

// ===========================================================================
// Records room: leaderboard + achievements
// ===========================================================================
void UI::drawLeaderboard(const GameManager& gm, float time) {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    drawBackdrop(rt, kAccent, time);
    drawTopBar("RECORDS ROOM", "Hall of fame, personal bests and achievements", gm.wallet(), true, time);

    // ---- Leaderboard panel --------------------------------------------------
    const Rectf left(40.0f, 102.0f, 590.0f, 584.0f);
    drawPanel(left, 26.0f, sf::Color(24, 30, 56, 246));
    drawText(rt, font_, "ALL-TIME LEADERBOARD", 62.0f, 120.0f, 19, kAccent, TextAlign::Left);
    textMid(608.0f, 130.0f, "TOP 30 RUNS  -  RANKED BY DISTANCE", 11, withAlpha(kMuted, 200), TextAlign::Right);

    const float colRank = 82.0f, colText = 108.0f, colDistR = 458.0f, colRewardR = 602.0f;
    drawText(rt, font_, "#", colRank, 154.0f, 11, withAlpha(kMuted, 205), TextAlign::Center);
    drawText(rt, font_, "COURSE / RIDE", colText, 154.0f, 11, withAlpha(kMuted, 205), TextAlign::Left);
    drawText(rt, font_, "DISTANCE", colDistR, 154.0f, 11, withAlpha(kMuted, 205), TextAlign::Right);
    drawText(rt, font_, "REWARD", colRewardR, 154.0f, 11, withAlpha(kMuted, 205), TextAlign::Right);
    sf::RectangleShape div({548.0f, 1.5f});
    div.setPosition(62.0f, 178.0f);
    div.setFillColor(sf::Color(255, 255, 255, 26));
    rt.draw(div);

    const auto& board = gm.leaderboard();
    if (board.empty()) {
        // Empty-state trophy illustration.
        const float cx = 335.0f, cy = 364.0f;
        fillCircle(rt, cx, cy, 78.0f, sf::Color(255, 255, 255, 10));
        fillRing(rt, cx, cy, 78.0f, 2.0f, sf::Color(255, 255, 255, 26));
        fillCircle(rt, cx, cy - 8.0f, 46.0f, withAlpha(kAccent, 26));
        drawIcon(ICON_Trophy, cx, cy - 8.0f, 32.0f, withAlpha(kAccent, 220));
        textMid(cx, cy + 78.0f, "No runs on the board yet", 23, kText);
        drawWrappedText(rt, font_, "Press PLAY on the main menu and drive your first climb. Every run is ranked here automatically.", 220.0f, cy + 102.0f, 230.0f, 14,
                        withAlpha(kMuted, 235), 1.25f, TextAlign::Center);
    } else {
        const int maxRows = std::min(7, static_cast<int>(board.size()));
        for (int i = 0; i < maxRows; ++i) {
            const LeaderboardEntry& e = board[static_cast<std::size_t>(i)];
            const float y = 188.0f + i * 56.0f;
            const sf::Color medal = i == 0 ? sf::Color(255, 204, 74) : (i == 1 ? sf::Color(198, 212, 232) : (i == 2 ? sf::Color(222, 148, 92) : sf::Color(120, 136, 176)));
            drawRoundedRect(rt, {60.0f, y, 550.0f, 50.0f}, 14.0f, i == 0 ? sf::Color(255, 196, 70, 24) : sf::Color(255, 255, 255, 10),
                            i == 0 ? withAlpha(kAccent, 90) : sf::Color(255, 255, 255, 16), 1.2f);
            fillCircle(rt, colRank, y + 25.0f, 15.0f, withAlpha(medal, i < 3 ? 235 : 70));
            textMid(colRank, y + 25.0f, std::to_string(i + 1), 15, i < 3 ? sf::Color(30, 26, 20) : kText);
            const int envId = std::max(0, std::min(ENV_COUNT - 1, e.environment));
            const int vehId = std::max(0, std::min(VEH_COUNT - 1, e.vehicle));
            textMid(colText, y + 17.0f, gm.environment(envId).name, 17, kText, TextAlign::Left);
            textMid(colText, y + 36.0f, gm.vehicle(vehId).name, 12, withAlpha(kMuted, 225), TextAlign::Left);
            textMid(colDistR, y + 25.0f, formatInt(static_cast<int>(e.distance)) + " m", 19, kText, TextAlign::Right);
            if (e.completed) {
                fillCircle(rt, colDistR + 18.0f, y + 25.0f, 8.5f, kGreen);
                drawCheckMark(colDistR + 18.0f, y + 25.0f, 5.2f, sf::Color(12, 42, 28), 2.0f);
            }
            textMid(colRewardR, y + 25.0f, "+" + formatInt(e.coins), 16, kAccent, TextAlign::Right);
        }
    }

    // Career totals footer.
    drawRoundedRect(rt, {60.0f, 604.0f, 550.0f, 64.0f}, 16.0f, sf::Color(14, 20, 42, 205), sf::Color(255, 255, 255, 22), 1.2f);
    const char* labels[3] = {"TOTAL RUNS", "TOTAL DISTANCE", "TOTAL FLIPS"};
    const std::string values[3] = {formatInt(gm.totalRuns()), formatInt(gm.stat("totalDistance")) + " m", formatInt(gm.stat("totalFlips"))};
    for (int i = 0; i < 3; ++i) {
        const float cx = 152.0f + i * 183.0f;
        textMid(cx, 621.0f, labels[i], 11, withAlpha(kMuted, 215), TextAlign::Center);
        textMid(cx, 646.0f, values[i], 20, i == 0 ? kAccent : kText, TextAlign::Center);
        if (i > 0) {
            sf::RectangleShape sep({1.5f, 36.0f});
            sep.setPosition(60.0f + i * 183.33f, 618.0f);
            sep.setFillColor(sf::Color(255, 255, 255, 24));
            rt.draw(sep);
        }
    }

    // ---- Achievements panel -------------------------------------------------
    const Rectf right(650.0f, 102.0f, 590.0f, 584.0f);
    drawPanel(right, 26.0f, sf::Color(24, 30, 56, 246));
    drawText(rt, font_, "ACHIEVEMENTS", 672.0f, 120.0f, 19, kAccent, TextAlign::Left);
    const dsa::DynamicArray<AchievementView> views = gm.achievementsSorted();
    int unlocked = 0;
    for (const auto& v : views) if (v.unlocked) ++unlocked;
    textMid(1218.0f, 130.0f, std::to_string(unlocked) + " / " + std::to_string(static_cast<int>(views.size())) + " UNLOCKED", 12,
            withAlpha(kMuted, 210), TextAlign::Right);

    for (int i = 0; i < static_cast<int>(views.size()); ++i) {
        const AchievementView& v = views[static_cast<std::size_t>(i)];
        const float y = 154.0f + i * 65.0f;
        drawRoundedRect(rt, {670.0f, y, 550.0f, 59.0f}, 14.0f, v.unlocked ? sf::Color(255, 196, 70, 22) : sf::Color(255, 255, 255, 8),
                        v.unlocked ? withAlpha(kAccent, 100) : sf::Color(255, 255, 255, 16), 1.2f);
        drawIconBox(696.0f, y + 29.5f, 42.0f, v.unlocked ? ICON_Star : ICON_Lock,
                    v.unlocked ? withAlpha(kAccent, 46) : sf::Color(255, 255, 255, 14),
                    v.unlocked ? kAccent : withAlpha(kMuted, 170));
        textMid(730.0f, y + 19.0f, v.name, 17, v.unlocked ? kText : withAlpha(kMuted, 220), TextAlign::Left);
        textMid(730.0f, y + 40.0f, v.description, 13, withAlpha(kMuted, v.unlocked ? 235 : 180), TextAlign::Left);
        if (v.unlocked) {
            fillCircle(rt, 1196.0f, y + 29.5f, 12.0f, kGreen);
            drawCheckMark(1196.0f, y + 29.5f, 7.5f, sf::Color(12, 42, 28), 2.6f);
        }
    }

    // Overall completion progress.
    const float frac = views.empty() ? 0.0f : static_cast<float>(unlocked) / static_cast<float>(views.size());
    textMid(672.0f, 632.0f, "BADGE PROGRESS", 11, withAlpha(kMuted, 215), TextAlign::Left);
    textMid(1218.0f, 632.0f, formatFloat(frac * 100.0f, 0) + "%", 13, kAccent, TextAlign::Right);
    drawRoundedRect(rt, {672.0f, 648.0f, 546.0f, 12.0f}, 6.0f, sf::Color(8, 12, 28, 215), sf::Color(255, 255, 255, 22), 1.0f);
    if (frac > 0.005f)
        drawRoundedRect(rt, {674.0f, 650.0f, std::max(8.0f, 542.0f * frac), 8.0f}, 4.0f, kAccent);
}

// ===========================================================================
// Settings
// ===========================================================================
bool UI::drawSettings(Settings& settings, float time) {
    if (!rt_) return false;
    sf::RenderTarget& rt = *rt_;
    bool changed = false;
    drawBackdrop(rt, kBlue, time);
    // Top bar without wallet.
    drawGradientRect(rt, {0.0f, 0.0f, VIRTUAL_W, 92.0f}, sf::Color(8, 12, 30, 190), sf::Color(8, 12, 30, 0));
    iconButton({28.0f, 24.0f, 48.0f, 48.0f}, ICON_Back, ACT_Back, -1, 2);
    drawText(rt, font_, "SETTINGS", 92.0f, 22.0f, 36, kText, TextAlign::Left, 0.0f, sf::Color::Transparent, true);
    drawText(rt, font_, "Audio, display and controls", 94.0f, 62.0f, 15, withAlpha(kMuted, 230), TextAlign::Left);
    sf::RectangleShape line({72.0f, 4.0f});
    line.setPosition(94.0f, 84.0f);
    line.setFillColor(kBlue);
    rt.draw(line);

    const Rectf panel(290.0f, 112.0f, 700.0f, 548.0f);
    drawPanel(panel, 26.0f, sf::Color(24, 30, 56, 246));
    drawText(rt, font_, "AUDIO", 326.0f, 134.0f, 13, kAccent, TextAlign::Left);

    // Music slider.
    textMid(326.0f, 170.0f, "Music Volume", 20, kText, TextAlign::Left);
    textMid(954.0f, 170.0f, formatFloat(settings.musicVolume, 0) + "%", 18, kAccent, TextAlign::Right);
    float mv = clampf(settings.musicVolume / 100.0f, 0.0f, 1.0f);
    if (slider(1, {332.0f, 202.0f, 616.0f, 16.0f}, mv, kAccent)) {
        settings.musicVolume = clampf(mv * 100.0f, 0.0f, 100.0f);
        changed = true;
    }
    // Sfx slider.
    textMid(326.0f, 248.0f, "Sound Effects Volume", 20, kText, TextAlign::Left);
    textMid(954.0f, 248.0f, formatFloat(settings.sfxVolume, 0) + "%", 18, kBlue, TextAlign::Right);
    float sv = clampf(settings.sfxVolume / 100.0f, 0.0f, 1.0f);
    if (slider(2, {332.0f, 280.0f, 616.0f, 16.0f}, sv, kBlue)) {
        settings.sfxVolume = clampf(sv * 100.0f, 0.0f, 100.0f);
        changed = true;
    }

    sf::RectangleShape sep({632.0f, 1.5f});
    sep.setPosition(324.0f, 320.0f);
    sep.setFillColor(sf::Color(255, 255, 255, 24));
    rt.draw(sep);
    drawText(rt, font_, "DISPLAY & FEEL", 326.0f, 334.0f, 13, kAccent, TextAlign::Left);
    drawToggle({322.0f, 356.0f, 636.0f, 62.0f}, settings.screenShake, ACT_ToggleShake, -1, "Screen Shake",
               "Camera thump on hard landings and crashes");
    drawToggle({322.0f, 426.0f, 636.0f, 62.0f}, settings.fullscreen, ACT_ToggleFullscreen, -1, "Fullscreen",
               "Borderless fullscreen instead of a resizable window");

    // Controls cheat-sheet.
    drawRoundedRect(rt, {322.0f, 502.0f, 636.0f, 134.0f}, 16.0f, sf::Color(14, 20, 42, 205), sf::Color(255, 255, 255, 22), 1.2f);
    drawText(rt, font_, "CONTROLS", 342.0f, 514.0f, 12, withAlpha(kMuted, 220), TextAlign::Left);
    textMid(342.0f, 548.0f, "Drive / accelerate", 15, withAlpha(kMuted, 240), TextAlign::Left);
    textMid(922.0f, 548.0f, "D  or  RIGHT ARROW  or  GAS pedal", 15, kText, TextAlign::Right);
    textMid(342.0f, 578.0f, "Brake / reverse", 15, withAlpha(kMuted, 240), TextAlign::Left);
    textMid(922.0f, 578.0f, "A  or  LEFT ARROW  or  BRAKE pedal", 15, kText, TextAlign::Right);
    textMid(342.0f, 608.0f, "Pause / quick restart", 15, withAlpha(kMuted, 240), TextAlign::Left);
    textMid(922.0f, 608.0f, "ESC or P    /    R (in pause menu)", 15, kText, TextAlign::Right);
    return changed;
}

// ===========================================================================
// In-game HUD
// ===========================================================================
namespace {
void drawUpChevron(sf::RenderTarget& rt, float cx, float cy, float size, sf::Color color) {
    sf::ConvexShape tri;
    tri.setPointCount(3);
    tri.setPoint(0, {cx, cy - size});
    tri.setPoint(1, {cx + size, cy + size * 0.72f});
    tri.setPoint(2, {cx - size, cy + size * 0.72f});
    tri.setFillColor(color);
    rt.draw(tri);
}
void drawDownChevron(sf::RenderTarget& rt, float cx, float cy, float size, sf::Color color) {
    sf::ConvexShape tri;
    tri.setPointCount(3);
    tri.setPoint(0, {cx, cy + size});
    tri.setPoint(1, {cx + size, cy - size * 0.72f});
    tri.setPoint(2, {cx - size, cy - size * 0.72f});
    tri.setFillColor(color);
    rt.draw(tri);
}
} // namespace

void UI::drawHud(const HudModel& hud, const dsa::LinkedList<ToastView>& toasts, float time) {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    const float W = VIRTUAL_W;

    // Subtle top vignette for readability.
    drawGradientRect(rt, {0.0f, 0.0f, W, 132.0f}, sf::Color(6, 10, 24, 156), sf::Color(6, 10, 24, 0));

    // ---- Distance card ------------------------------------------------------
    const Rectf distCard(22.0f, 18.0f, 264.0f, 74.0f);
    drawRoundedRect(rt, {distCard.x, distCard.y + 4.0f, distCard.w, distCard.h}, 18.0f, sf::Color(0, 0, 0, 70));
    drawRoundedRect(rt, sf::Rect<float>(distCard.x, distCard.y, distCard.w, distCard.h), 18.0f, sf::Color(20, 27, 54, 226),
                    sf::Color(255, 255, 255, 34), 1.6f);
    drawIconBox(49.0f, 51.0f, 38.0f, ICON_Flag, withAlpha(kAccent, 40), kAccent);
    drawText(rt, font_, formatInt(static_cast<int>(hud.distance)) + " m", 77.0f, 28.0f, 27, kText, TextAlign::Left, 0.0f, sf::Color::Transparent, true);
    textMid(78.0f, 62.0f, "of " + formatInt(static_cast<int>(hud.finish)) + " m", 12, withAlpha(kMuted, 235), TextAlign::Left);
    const float dProg = clampf(hud.distance / std::max(1.0f, hud.finish), 0.0f, 1.0f);
    drawRoundedRect(rt, {36.0f, 80.0f, 236.0f, 5.0f}, 2.5f, sf::Color(8, 12, 28, 220));
    if (dProg > 0.005f) drawRoundedRect(rt, {36.0f, 80.0f, std::max(5.0f, 236.0f * dProg), 5.0f}, 2.5f, kAccent);

    // ---- Fuel gauge ---------------------------------------------------------
    const float fuel = clampf(hud.fuel01, 0.0f, 1.0f);
    const bool warn = hud.lowFuel || hud.outOfFuel || fuel < 0.20f;
    const float blink = 0.55f + 0.45f * std::sin(time * 9.0f);
    const sf::Color fuelCol = hud.outOfFuel ? kRed : (fuel < 0.18f ? kRed : (fuel < 0.38f ? kAccent : kGreen));
    const Rectf fuelCard(22.0f, 100.0f, 264.0f, 50.0f);
    drawRoundedRect(rt, sf::FloatRect(fuelCard.x, fuelCard.y, fuelCard.w, fuelCard.h), 16.0f, sf::Color(20, 27, 54, 222),
                    warn ? withAlpha(fuelCol, static_cast<int>(120.0f + 110.0f * blink)) : sf::Color(255, 255, 255, 30), warn ? 2.0f : 1.5f);
    drawIcon(ICON_Fuel, 48.0f, 125.0f, 11.0f, fuelCol);
    textMid(68.0f, 115.0f, "FUEL", 11, withAlpha(kMuted, 220), TextAlign::Left);
    if (hud.outOfFuel) {
        textMid(270.0f, 115.0f, "EMPTY", 12, withAlpha(kRed, static_cast<int>(150.0f + 105.0f * blink)), TextAlign::Right);
    } else if (hud.lowFuel) {
        textMid(270.0f, 115.0f, "LOW FUEL", 12, withAlpha(fuelCol, static_cast<int>(150.0f + 105.0f * blink)), TextAlign::Right);
    } else {
        textMid(270.0f, 115.0f, formatFloat(fuel * 100.0f, 0) + "%", 12, withAlpha(kMuted, 235), TextAlign::Right);
    }
    drawRoundedRect(rt, {68.0f, 128.0f, 202.0f, 12.0f}, 6.0f, sf::Color(8, 12, 28, 230), sf::Color(255, 255, 255, 22), 1.0f);
    if (fuel > 0.01f) {
        const float fw = std::max(7.0f, 198.0f * fuel);
        drawRoundedRect(rt, {70.0f, 130.0f, fw, 8.0f}, 4.0f, fuelCol);
        drawRoundedRect(rt, {72.0f, 130.6f, std::max(0.0f, fw - 4.0f), 2.8f}, 1.4f, sf::Color(255, 255, 255, 58));
    }
    if (warn) {
        const std::string msg = hud.outOfFuel ? "OUT OF FUEL!" : "LOW FUEL - GRAB A JERRYCAN!";
        drawRoundedRect(rt, {22.0f, 156.0f, 264.0f, 28.0f}, 14.0f, withAlpha(kRed, static_cast<int>(175.0f + 55.0f * blink)));
        textMid(154.0f, 170.0f, msg, 13, sf::Color(255, 255, 255, 245));
    }

    // ---- Centre progress ----------------------------------------------------
    drawRoundedRect(rt, {338.0f, 18.0f, 454.0f, 58.0f}, 18.0f, sf::Color(20, 27, 54, 224), sf::Color(255, 255, 255, 30), 1.5f);
    const std::string envName = hud.env ? hud.env->name : "Course";
    textMid(356.0f, 34.0f, envName, 15, kText, TextAlign::Left);
    textMid(774.0f, 34.0f, "FINISH", 12, withAlpha(kAccent, 235), TextAlign::Right);
    const float pbX = 356.0f, pbY = 52.0f, pbW = 418.0f, pbH = 12.0f;
    drawRoundedRect(rt, {pbX, pbY, pbW, pbH}, 6.0f, sf::Color(8, 12, 28, 230), sf::Color(255, 255, 255, 24), 1.0f);
    if (dProg > 0.01f) drawRoundedRect(rt, {pbX + 2.0f, pbY + 2.0f, std::max(6.0f, (pbW - 4.0f) * dProg), pbH - 4.0f}, 4.0f,
                                       lerpColor(kGreen, kAccent, dProg));
    const float markerX = clampf(pbX + 2.0f + (pbW - 4.0f) * dProg, pbX + 6.0f, pbX + pbW - 6.0f);
    fillCircle(rt, markerX, pbY + pbH * 0.5f, 8.0f, sf::Color(10, 14, 30, 240));
    fillCircle(rt, markerX, pbY + pbH * 0.5f, 5.0f, kText);

    // ---- Top-right stat pills ----------------------------------------------
    drawRoundedRect(rt, {800.0f, 18.0f, 104.0f, 46.0f}, 16.0f, sf::Color(20, 27, 54, 224), sf::Color(255, 255, 255, 30), 1.5f);
    drawIcon(ICON_Star, 824.0f, 41.0f, 11.0f, kAccent);
    textMid(842.0f, 41.0f, "x" + std::to_string(hud.flips), 20, kText, TextAlign::Left);

    drawRoundedRect(rt, {912.0f, 18.0f, 138.0f, 46.0f}, 16.0f, sf::Color(20, 27, 54, 224), sf::Color(255, 255, 255, 30), 1.5f);
    drawCoin(938.0f, 41.0f, 12.0f);
    textMid(958.0f, 41.0f, formatInt(hud.coins), 21, kText, TextAlign::Left);

    drawRoundedRect(rt, {1060.0f, 18.0f, 138.0f, 46.0f}, 16.0f, sf::Color(20, 27, 54, 224), sf::Color(255, 255, 255, 30), 1.5f);
    textMid(1129.0f, 41.0f, formatFloat(hud.speedKmh, 0) + " km/h", 18, hud.speedKmh > 70.0f ? kAccent : kText, TextAlign::Center);

    iconButton({1206.0f, 18.0f, 46.0f, 46.0f}, ICON_Pause, ACT_Pause, -1, 1, hud.playing);

    // ---- Toast feed (custom LinkedList drawn newest-first up to 3) ----------
    int toastCount = 0;
    toasts.forEach([&](const ToastView& t) {
        if (t.alpha > 0.01f && toastCount < 3) ++toastCount;
    });
    float ty = 94.0f;
    int ti = 0;
    toasts.forEach([&](const ToastView& t) {
        if (t.alpha <= 0.01f || ti >= 3) return;
        const float a = clampf(t.alpha, 0.0f, 1.0f);
        const float tw = clampf(textWidth(font_, t.text, 18) + 46.0f, 140.0f, 580.0f);
        drawRoundedRect(rt, {640.0f - tw * 0.5f, ty + 3.0f, tw, 32.0f}, 16.0f, sf::Color(0, 0, 0, static_cast<int>(64.0f * a)));
        drawRoundedRect(rt, {640.0f - tw * 0.5f, ty, tw, 32.0f}, 16.0f, sf::Color(10, 14, 32, static_cast<int>(198.0f * a)),
                        withAlpha(t.color, static_cast<int>(140.0f * a)), 1.5f);
        textMid(640.0f, ty + 16.0f, t.text, 18, withAlpha(t.color, static_cast<int>(255.0f * a)));
        ty += 36.0f;
        ++ti;
    });

    // Air-time badge.
    if (hud.airTime > 0.55f) {
        const float airY = 94.0f + std::max(1, toastCount) * 36.0f + 8.0f;
        drawRoundedRect(rt, {512.0f, airY, 256.0f, 38.0f}, 19.0f, sf::Color(22, 30, 62, 226), withAlpha(kAccent, 200), 2.0f);
        drawIcon(ICON_Star, 540.0f, airY + 19.0f, 11.0f, kAccent);
        textMid(560.0f, airY + 19.0f, "AIR TIME  " + formatFloat(hud.airTime, 1) + "s", 18, kAccent, TextAlign::Left);
    }

    // ---- On-screen pedals ---------------------------------------------------
    // Pedal regions are only interactive while actually racing.
    if (hud.playing) {
        brakeRect_ = {32.0f, 556.0f, 158.0f, 138.0f};
        gasRect_ = {1090.0f, 556.0f, 158.0f, 138.0f};
    } else {
        brakeRect_ = {};
        gasRect_ = {};
    }
    const bool canDrive = hud.playing;
    const bool gasDown = canDrive && hud.accelerating;
    const bool brakeDown = canDrive && hud.braking;

    // Key hint above brake.
    drawRoundedRect(rt, {42.0f, 522.0f, 138.0f, 24.0f}, 12.0f, sf::Color(10, 14, 32, 176));
    textMid(111.0f, 534.0f, "A / D  or  ARROWS", 11, withAlpha(kText, 220), TextAlign::Center);
    drawRoundedRect(rt, {1100.0f, 522.0f, 138.0f, 24.0f}, 12.0f, sf::Color(10, 14, 32, 176));
    textMid(1169.0f, 534.0f, "HOLD TO DRIVE", 11, withAlpha(kText, 220), TextAlign::Center);

    // Brake pedal (bottom-left).
    {
        const float lift = brakeDown ? 2.0f : 0.0f;
        const sf::FloatRect pr(brakeRect_.x, brakeRect_.y + lift, brakeRect_.w, brakeRect_.h);
        drawRoundedRect(rt, {pr.left, brakeRect_.y + 6.0f, pr.width, pr.height}, 30.0f, sf::Color(0, 0, 0, 86));
        const sf::Color fill = brakeDown ? sf::Color(252, 104, 92, 246) : (canDrive ? sf::Color(154, 58, 62, 220) : sf::Color(56, 62, 84, 170));
        const sf::Color txt = canDrive ? sf::Color(255, 248, 246, 248) : sf::Color(200, 206, 220, 160);
        drawRoundedRect(rt, pr, 30.0f, fill, brakeDown ? sf::Color(255, 220, 214, 230) : sf::Color(255, 190, 184, 130), brakeDown ? 3.0f : 2.0f);
        drawRoundedRect(rt, {pr.left + 12.0f, pr.top + 8.0f, pr.width - 24.0f, 26.0f}, 13.0f, sf::Color(255, 255, 255, brakeDown ? 46 : 24));
        drawDownChevron(rt, pr.left + pr.width * 0.5f, pr.top + 50.0f, 15.0f, txt);
        textMid(pr.left + pr.width * 0.5f, pr.top + 96.0f, "BRAKE", 27, txt, TextAlign::Center, 1.6f, sf::Color(40, 8, 10, 150));
    }
    // Gas pedal (bottom-right).
    {
        const float lift = gasDown ? 2.0f : 0.0f;
        const sf::FloatRect pr(gasRect_.x, gasRect_.y + lift, gasRect_.w, gasRect_.h);
        drawRoundedRect(rt, {pr.left, gasRect_.y + 6.0f, pr.width, pr.height}, 30.0f, sf::Color(0, 0, 0, 86));
        const sf::Color fill = gasDown ? sf::Color(96, 226, 150, 248) : (canDrive ? sf::Color(36, 144, 98, 222) : sf::Color(56, 62, 84, 170));
        const sf::Color txt = gasDown ? sf::Color(12, 48, 30, 250) : (canDrive ? sf::Color(244, 255, 248, 248) : sf::Color(200, 206, 220, 160));
        drawRoundedRect(rt, pr, 30.0f, fill, gasDown ? sf::Color(230, 255, 238, 235) : sf::Color(176, 255, 214, 130), gasDown ? 3.0f : 2.0f);
        drawRoundedRect(rt, {pr.left + 12.0f, pr.top + 8.0f, pr.width - 24.0f, 26.0f}, 13.0f, sf::Color(255, 255, 255, gasDown ? 56 : 24));
        drawUpChevron(rt, pr.left + pr.width * 0.5f, pr.top + 50.0f, 15.0f, txt);
        textMid(pr.left + pr.width * 0.5f, pr.top + 96.0f, "GAS", 28, txt, TextAlign::Center, 1.6f, withAlpha(sf::Color(6, 34, 20), 150));
    }
    (void)time;
}

// ===========================================================================
// Pause overlay
// ===========================================================================
void UI::drawPause(float time) {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    sf::RectangleShape dim({VIRTUAL_W, VIRTUAL_H});
    dim.setFillColor(sf::Color(6, 10, 24, 178));
    rt.draw(dim);
    const float breathe = 0.5f + 0.5f * std::sin(time * 2.6f);
    const Rectf panel(390.0f, 138.0f, 500.0f, 436.0f);
    drawPanel(panel, 30.0f, sf::Color(26, 33, 62, 250), withAlpha(kAccent, 70), 2.0f);
    fillCircle(rt, 640.0f, 196.0f, 46.0f + breathe * 4.0f, withAlpha(kAccent, 26));
    fillRing(rt, 640.0f, 196.0f, 40.0f + breathe * 3.0f, 2.0f, withAlpha(kAccent, 120));
    fillCircle(rt, 640.0f, 196.0f, 32.0f, kAccent);
    drawIcon(ICON_Pause, 640.0f, 196.0f, 17.0f, sf::Color(36, 28, 16));
    textMid(640.0f, 258.0f, "PAUSED", 44, kText, TextAlign::Center, 1.5f, sf::Color(8, 12, 28, 190), true);
    textMid(640.0f, 300.0f, "Take a breath. The hills are not going anywhere.", 15, withAlpha(kMuted, 235), TextAlign::Center);

    button({432.0f, 330.0f, 416.0f, 54.0f}, "RESUME", ACT_Resume, -1, 0, true, ICON_Play);
    button({432.0f, 394.0f, 416.0f, 50.0f}, "RESTART RUN", ACT_Restart, -1, 1, true, ICON_Back);
    button({432.0f, 454.0f, 416.0f, 48.0f}, "MAIN MENU", ACT_MainMenu, -1, 2, true, ICON_Exit);
    textMid(640.0f, 532.0f, "ESC or P to resume", 13, withAlpha(kMuted, 200), TextAlign::Center);
}

// ===========================================================================
// Game over panel
// ===========================================================================
void UI::drawGameOver(const RunSummary& summary, const EnvironmentConfig& env, const VehicleConfig& vehicle,
                      float appear, float time) {
    if (!rt_) return;
    sf::RenderTarget& rt = *rt_;
    const float a = clampf(appear, 0.0f, 1.0f);
    if (a <= 0.001f) return;
    // Dimming overlay fades in.
    sf::RectangleShape dim({VIRTUAL_W, VIRTUAL_H});
    dim.setFillColor(sf::Color(6, 10, 24, static_cast<sf::Uint8>(clampf(a * 188.0f, 0.0f, 188.0f))));
    rt.draw(dim);
    const float ease = 1.0f - std::pow(1.0f - a, 3.0f);
    const float oy = (1.0f - ease) * 44.0f;
    const float fadeA = clampf(ease * 1.4f, 0.0f, 1.0f);
    const int alphaMul = static_cast<int>(fadeA * 255.0f);
    const bool ready = appear > 0.86f;

    const float px = 350.0f, py = 56.0f + oy, pw = 580.0f, ph = 592.0f;
    drawRoundedRect(rt, {px, py + 10.0f, pw, ph}, 30.0f, sf::Color(0, 0, 0, static_cast<int>(90.0f * fadeA)));
    drawRoundedRect(rt, {px, py, pw, ph}, 30.0f, sf::Color(27, 34, 64, static_cast<int>(250.0f * fadeA)),
                    withAlpha(summary.completed ? kAccent : kRed, static_cast<int>(150.0f * fadeA)), 2.5f);
    // Top accent sweep.
    drawRoundedRect(rt, {px + 26.0f, py + 1.0f, pw - 52.0f, 4.0f}, 2.0f, withAlpha(summary.completed ? kAccent : kRed, static_cast<int>(200.0f * fadeA)));

    // Emblem.
    const sf::Color emblem = summary.completed ? kAccent : kRed;
    fillCircle(rt, 640.0f, py + 50.0f, 40.0f, sf::Color(0, 0, 0, static_cast<int>(60.0f * fadeA)));
    fillCircle(rt, 640.0f, py + 46.0f, 36.0f, withAlpha(emblem, alphaMul));
    fillRing(rt, 640.0f, py + 46.0f, 42.0f, 2.0f, withAlpha(emblem, static_cast<int>(90.0f * fadeA)));
    drawIcon(summary.completed ? ICON_Trophy : ICON_Flag, 640.0f, py + 46.0f, 19.0f,
             withAlpha(summary.completed ? sf::Color(40, 28, 8) : sf::Color(255, 255, 255), alphaMul));

    const std::string title = summary.completed ? "COURSE CONQUERED!" : "RUN OVER";
    textMid(640.0f, py + 112.0f, title, 42, withAlpha(summary.completed ? kAccent : kText, alphaMul), TextAlign::Center,
            1.5f, sf::Color(8, 12, 28, static_cast<int>(190.0f * fadeA)), true);
    textMid(640.0f, py + 150.0f, env.name + "  |  " + vehicle.name, 14, withAlpha(kMuted, alphaMul), TextAlign::Center);

    // Big distance readout + new best badge.
    const std::string distText = formatInt(static_cast<int>(summary.distance)) + " m";
    textMid(640.0f, py + 196.0f, distText, 50, withAlpha(kText, alphaMul), TextAlign::Center, 1.8f, sf::Color(8, 12, 28, static_cast<int>(180.0f * fadeA)), true);
    if (summary.newBest) {
        const float dw = textWidth(font_, distText, 50);
        const float bw = textWidth(font_, "NEW BEST!", 13) + 26.0f;
        const float bx = 640.0f + dw * 0.5f + 14.0f;
        const float by = py + 190.0f;
        drawRoundedRect(rt, {bx, by, bw, 28.0f}, 14.0f, withAlpha(kGreen, static_cast<int>(220.0f * fadeA)));
        textMid(bx + bw * 0.5f, by + 14.0f, "NEW BEST!", 13, sf::Color(10, 42, 26, alphaMul), TextAlign::Center);
    }

    // Rewards breakdown box.
    const float boxX = 386.0f, boxY = py + 238.0f, boxW = 508.0f, boxH = 190.0f;
    drawRoundedRect(rt, {boxX, boxY, boxW, boxH}, 20.0f, sf::Color(14, 20, 42, static_cast<int>(215.0f * fadeA)),
                    sf::Color(255, 255, 255, static_cast<int>(24.0f * fadeA)), 1.2f);
    const float lx = boxX + 26.0f, rx = boxX + boxW - 26.0f;
    auto row = [&](float cy, const std::string& label, const std::string& value, sf::Color valueCol) {
        textMid(lx, cy, label, 16, withAlpha(kMuted, alphaMul), TextAlign::Left);
        textMid(rx, cy, value, 19, withAlpha(valueCol, alphaMul), TextAlign::Right);
    };
    row(boxY + 26.0f, "Coins collected", "+" + formatInt(summary.coinsCollected), kText);
    const std::string flipLabel = summary.flips > 0 ? "Flip bonuses (" + std::to_string(summary.flips) + " landed)" : "Flip bonuses";
    row(boxY + 57.0f, flipLabel, "+" + formatInt(summary.flipBonuses), kText);
    row(boxY + 88.0f, "Distance bonus", "+" + formatInt(summary.distanceBonus), kText);
    row(boxY + 119.0f, summary.completed ? "Completion bonus" : "Completion bonus (finish the course)",
        "+" + formatInt(summary.completionBonus), summary.completed ? kText : withAlpha(kMuted, alphaMul));
    sf::RectangleShape div({boxW - 52.0f, 1.5f});
    div.setPosition(lx, boxY + 138.0f);
    div.setFillColor(sf::Color(255, 255, 255, static_cast<int>(28.0f * fadeA)));
    rt.draw(div);
    textMid(lx, boxY + 162.0f, "TOTAL REWARDS", 14, withAlpha(kAccent, alphaMul), TextAlign::Left);
    drawCoin(rx - textWidth(font_, "+" + formatInt(summary.totalRewards), 28) - 20.0f, boxY + 162.0f, 11.0f);
    textMid(rx, boxY + 162.0f, "+" + formatInt(summary.totalRewards), 28, withAlpha(kAccent, alphaMul), TextAlign::Right);

    // Buttons.
    button({386.0f, py + 446.0f, 244.0f, 52.0f}, "RESTART", ACT_Restart, -1, 0, ready, ICON_Play);
    button({650.0f, py + 446.0f, 244.0f, 52.0f}, "MAIN MENU", ACT_MainMenu, -1, 2, ready, ICON_Back);
    textMid(640.0f, py + 526.0f, "Press R to restart instantly", 13, withAlpha(kMuted, static_cast<int>(205.0f * fadeA)), TextAlign::Center);
    (void)time;
}

} // namespace hca
