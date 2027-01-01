#pragma once

// Procedural parallax backgrounds: gradient skies, sun/planet, clouds, layered
// mountain ridges built from noise, mesas, volcano cones, aurora and weather.
#include "Camera.h"
#include "Common.h"
#include "DSA.h"
#include "GameManager.h"

namespace hca {

class Background {
public:
    void reset(const EnvironmentConfig& env, uint32_t layoutSeed);
    void update(float dt, float cameraX, float cameraY);
    void draw(sf::RenderTarget& rt, float time) const;

    const EnvironmentConfig& environment() const { return *env_; }
    std::size_t weatherCount() const { return motes_.size(); }

private:
    enum class Weather { None, Snow, Leaves, Embers, Motes, Dust, Pollen };
    enum class RidgeStyle { Rolling, Peaks, Dunes, Mesas, Craters };

    struct Star { float x = 0, y = 0, size = 1.0f, phase = 0, speed = 1.0f; sf::Color tint; };
    struct Cloud { float x = 0, y = 0, scale = 1.0f, speed = 6.0f; int alpha = 120; int layer = 0; };
    struct Mesa { float x = 0, width = 160, height = 120, baseY = 560, colorMix = 0.0f; };
    struct Mote {
        float x = 0, y = 0, vx = 0, vy = 0, size = 1.0f, phase = 0, spin = 0;
        int kind = 0;
        sf::Color color;
    };

    float ridgeHeight(int layer, float u, RidgeStyle style, float amplitude, float freq) const;
    void drawRidge(sf::RenderTarget& rt, int layer, RidgeStyle style, sf::Color top, sf::Color bottom,
                   float parallax, float baseY, float amplitude, float freq, float snowFrom = 2.0f,
                   bool rim = true) const;
    void drawSky(sf::RenderTarget& rt) const;
    void drawStars(sf::RenderTarget& rt, float time) const;
    void drawCelestial(sf::RenderTarget& rt, float time) const;
    void drawAurora(sf::RenderTarget& rt, float time) const;
    void drawVolcanoes(sf::RenderTarget& rt, float time) const;
    void drawMesas(sf::RenderTarget& rt, float parallax, float baseY, float shiftY,
                   sf::Color body, sf::Color cap, sf::Color strata) const;
    void drawClouds(sf::RenderTarget& rt, float time, int layer) const;
    void drawPines(sf::RenderTarget& rt, float parallax, float baseY, float amplitude, float freq, sf::Color color) const;
    void drawCraterMarks(sf::RenderTarget& rt, float parallax, float baseY, float amplitude, float freq) const;
    void drawHaze(sf::RenderTarget& rt, float y, float height, float alpha) const;
    void drawWeather(sf::RenderTarget& rt, float time) const;
    void drawBirds(sf::RenderTarget& rt, float time) const;
    float frac01(float v) const { return v - std::floor(v); }

    const EnvironmentConfig* env_ = nullptr;
    uint32_t seed_ = 1;
    float camX_ = 0.0f, camY_ = 0.0f;
    Weather weather_ = Weather::None;

    dsa::DynamicArray<Star> stars_;
    dsa::DynamicArray<Cloud> clouds_;
    dsa::DynamicArray<Mesa> mesas_;
    dsa::DynamicArray<Mote> motes_;

    // shooting star state (night skies)
    float shootTimer_ = 4.0f, shootLife_ = 0.0f, shootX_ = 0.0f, shootY_ = 0.0f;
    Rng cloudRng_{0x51C10D5u};
};

} // namespace hca
