#pragma once

// Small drawing helpers shared by the procedural UI, backgrounds and vehicles.
#include <SFML/Graphics.hpp>

#include <string>

namespace hca {

enum class TextAlign { Left = 0, Center = 1, Right = 2 };

void drawRoundedRect(sf::RenderTarget& rt, const sf::FloatRect& r, float radius, sf::Color fill,
                     sf::Color outline = sf::Color::Transparent, float outlineThickness = 0.0f);
void drawGradientRect(sf::RenderTarget& rt, const sf::FloatRect& r, sf::Color top, sf::Color bottom);
void drawGradientRectH(sf::RenderTarget& rt, const sf::FloatRect& r, sf::Color left, sf::Color right);
void drawText(sf::RenderTarget& rt, const sf::Font& font, const std::string& text, float x, float y,
              unsigned size, sf::Color color, TextAlign align = TextAlign::Left, float outline = 0.0f,
              sf::Color outlineColor = sf::Color::Transparent, bool shadow = false);
float textWidth(const sf::Font& font, const std::string& text, unsigned size);
float drawWrappedText(sf::RenderTarget& rt, const sf::Font& font, const std::string& text, float x, float y,
                      float maxWidth, unsigned size, sf::Color color, float lineHeight = 1.16f,
                      TextAlign align = TextAlign::Left);
std::string formatInt(int value);
std::string formatFloat(float value, int decimals);

} // namespace hca
