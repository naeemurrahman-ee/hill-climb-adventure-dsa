#pragma once

// Procedural terrain: smooth hill function, chunked segment list (for the DSA
// binary search and culling), Box2D chain points, decorations and finish gate.
#include "Camera.h"
#include "Common.h"
#include "DSA.h"
#include "GameManager.h"

#include <vector>

namespace hca {

enum class DecorKind : uint8_t {
    Tree, Pine, Bush, Grass, Flower, Mushroom, Cactus, Rock, Boulder, SnowRock,
    DeadTree, Crystal, IceSpike, LavaVent
};

struct Decoration {
    DecorKind kind = DecorKind::Grass;
    float x = 0.0f;
    float yOffset = 0.0f;
    float scale = 1.0f;
    float variant = 0.0f;
};

struct TerrainSegment {
    int index = 0;
    float startX = 0.0f, endX = 0.0f;
    std::vector<Vec2> points;          // dense height samples, sorted by x
    std::vector<Decoration> decorations;
};

class Terrain {
public:
    void generate(const EnvironmentConfig& env, uint32_t layoutSeed);

    float heightAt(float x) const;
    float slopeAt(float x) const;
    int segmentAt(float x) const; // binary search over sorted segments

    const dsa::DynamicArray<TerrainSegment>& segments() const { return segments_; }
    const b2Vec2* chainData() const { return chain_.data(); }
    int chainCount() const { return static_cast<int>(chain_.size()); }
    float finishX() const { return finishX_; }
    float startX() const { return minX_; }
    float endX() const { return maxX_; }
    const EnvironmentConfig& environment() const { return env_; }

    void draw(sf::RenderTarget& rt, const Camera& cam, const sf::Font& font, float time) const;

private:
    float computeHeight(float x) const;
    void generateDecorations();
    void drawDecoration(sf::RenderTarget& rt, const Camera& cam, const Decoration& d, float time) const;
    void drawFinishGate(sf::RenderTarget& rt, const Camera& cam, const sf::Font& font, float time) const;

    EnvironmentConfig env_;
    bool valid_ = false;
    uint32_t layoutSeed_ = 0, envSeed_ = 0;
    float amp_ = 3.0f, freq_ = 1.0f, rough_ = 0.35f;
    float minX_ = -18.0f, maxX_ = 1018.0f, finishX_ = 1000.0f, sampleStep_ = 0.75f, chunkSize_ = 24.0f;
    dsa::DynamicArray<TerrainSegment> segments_;
    dsa::DynamicArray<b2Vec2> chain_;
};

} // namespace hca
