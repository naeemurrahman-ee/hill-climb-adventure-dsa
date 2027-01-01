#pragma once

// Procedural vector-art renderer for all seven vehicles. Shared by gameplay
// (camera-transformed, physics wheel positions) and menu previews.
#include "Camera.h"
#include "Vehicle.h"

namespace hca {

class VehicleArt {
public:
    static void draw(sf::RenderTarget& rt, const Camera& cam, const Vehicle& vehicle, float time);
    static void drawPreview(sf::RenderTarget& rt, const VehicleConfig& cfg, sf::Vector2f bodyScreenPos,
                            float pixelsPerMetre, float wheelSpinRad, float time);
};

} // namespace hca
