#include "GraphicsUtil.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

namespace hca {

void drawRoundedRect(sf::RenderTarget& rt, const sf::FloatRect& r, float radius, sf::Color fill,
                     sf::Color outline, float outlineThickness) {
    if (r.width <= 0.0f || r.height <= 0.0f) return;
    radius = std::max(0.0f, std::min(radius, std::min(r.width, r.height) * 0.5f));
    if (radius < 0.5f) {
        sf::RectangleShape shape({r.width, r.height});
        shape.setPosition(r.left, r.top);
        shape.setFillColor(fill);
        if (outlineThickness > 0.0f) {
            shape.setOutlineColor(outline);
            shape.setOutlineThickness(outlineThickness);
        }
        rt.draw(shape);
        return;
    }
    const int seg = 6;
    sf::ConvexShape shape;
    shape.setPointCount(4 * (seg + 1));
    const float cx[4] = {r.left + radius, (r.left + r.width) - radius, (r.left + r.width) - radius, r.left + radius};
    const float cy[4] = {r.top + radius, r.top + radius, (r.top + r.height) - radius, (r.top + r.height) - radius};
    const float startDeg[4] = {180.0f, 270.0f, 0.0f, 90.0f};
    int idx = 0;
    for (int c = 0; c < 4; ++c) {
        for (int s = 0; s <= seg; ++s) {
            const float a = (startDeg[c] + 90.0f * static_cast<float>(s) / static_cast<float>(seg)) * 3.14159265f / 180.0f;
            shape.setPoint(idx++, {cx[c] + std::cos(a) * radius, cy[c] + std::sin(a) * radius});
        }
    }
    shape.setFillColor(fill);
    if (outlineThickness > 0.0f) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(outlineThickness);
    }
    rt.draw(shape);
}

void drawGradientRect(sf::RenderTarget& rt, const sf::FloatRect& r, sf::Color top, sf::Color bottom) {
    sf::VertexArray va(sf::Quads, 4);
    va[0] = sf::Vertex({r.left, r.top}, top);
    va[1] = sf::Vertex({(r.left + r.width), r.top}, top);
    va[2] = sf::Vertex({(r.left + r.width), (r.top + r.height)}, bottom);
    va[3] = sf::Vertex({r.left, (r.top + r.height)}, bottom);
    rt.draw(va);
}

void drawGradientRectH(sf::RenderTarget& rt, const sf::FloatRect& r, sf::Color left, sf::Color right) {
    sf::VertexArray va(sf::Quads, 4);
    va[0] = sf::Vertex({r.left, r.top}, left);
    va[1] = sf::Vertex({(r.left + r.width), r.top}, right);
    va[2] = sf::Vertex({(r.left + r.width), (r.top + r.height)}, right);
    va[3] = sf::Vertex({r.left, (r.top + r.height)}, left);
    rt.draw(va);
}

float textWidth(const sf::Font& font, const std::string& text, unsigned size) {
    sf::Text t;
    t.setFont(font);
    t.setString(text);
    t.setCharacterSize(size);
    return t.getLocalBounds().left + t.getLocalBounds().width;
}

void drawText(sf::RenderTarget& rt, const sf::Font& font, const std::string& text, float x, float y,
              unsigned size, sf::Color color, TextAlign align, float outline, sf::Color outlineColor,
              bool shadow) {
    if (text.empty()) return;
    sf::Text t;
    t.setFont(font);
    t.setString(text);
    t.setCharacterSize(size);
    t.setFillColor(color);
    const sf::FloatRect b = t.getLocalBounds();
    const float alignFactor = align == TextAlign::Left ? 0.0f : (align == TextAlign::Center ? 0.5f : 1.0f);
    const float px = x - b.left - b.width * alignFactor;
    const float py = y - b.top;
    if (shadow) {
        sf::Text sh = t;
        sh.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(color.a * 0.38f)));
        sh.setPosition(px + std::max(2.0f, size * 0.045f), py + std::max(2.0f, size * 0.055f));
        if (outline > 0.0f) {
            sh.setOutlineThickness(outline);
            sh.setOutlineColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(color.a * 0.38f)));
        }
        rt.draw(sh);
    }
    if (outline > 0.0f) {
        t.setOutlineThickness(outline);
        t.setOutlineColor(outlineColor);
    }
    t.setPosition(px, py);
    rt.draw(t);
}

float drawWrappedText(sf::RenderTarget& rt, const sf::Font& font, const std::string& text, float x, float y,
                      float maxWidth, unsigned size, sf::Color color, float lineHeight, TextAlign align) {
    std::istringstream words(text);
    std::string word, line, out;
    std::vector<std::string> lines;
    while (words >> word) {
        std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && textWidth(font, candidate, size) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
    }
    if (!line.empty()) lines.push_back(line);
    float cy = y;
    const float step = size * lineHeight;
    for (const auto& l : lines) {
        drawText(rt, font, l, x, cy, size, color, align);
        cy += step;
    }
    return cy;
}

std::string formatInt(int value) {
    bool neg = value < 0;
    long long v = neg ? -static_cast<long long>(value) : static_cast<long long>(value);
    std::string digits = std::to_string(v);
    std::string out;
    int count = 0;
    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; --i) {
        out.push_back(digits[static_cast<std::size_t>(i)]);
        if (++count % 3 == 0 && i > 0) out.push_back(',');
    }
    if (neg) out.push_back('-');
    std::reverse(out.begin(), out.end());
    return out;
}

std::string formatFloat(float value, int decimals) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(decimals) << value;
    return ss.str();
}

} // namespace hca
