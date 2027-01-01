#pragma once

// Smooth chase camera with speed/air zoom, look-ahead and screen shake.
#include "Common.h"

namespace hca {

class Camera {
public:
    void reset(const Vec2& focus);
    void update(float dt, const Vec2& focus, const Vec2& velocity, bool grounded);
    void addShake(float magnitudePixels, float duration);
    void setShakeEnabled(bool enabled) { shakeEnabled_ = enabled; if (!enabled) shakeTime_ = 0.0f; }

    Vec2 worldToScreen(const Vec2& world) const;
    Vec2 screenToWorld(const Vec2& screen) const;
    float scale() const { return PPM * zoom_; } // screen pixels per world metre
    float halfWidth() const { return VIRTUAL_W * 0.5f / scale(); }
    float halfHeight() const { return VIRTUAL_H * 0.5f / scale(); }
    float x() const { return pos_.x; }
    float y() const { return pos_.y; }
    float zoom() const { return zoom_; }
    float px() const { return VIRTUAL_W * 0.5f + shake_.x; }
    float py() const { return VIRTUAL_H * 0.5f + shake_.y; }

private:
    Vec2 pos_{4.0f, 3.0f};
    float zoom_ = 0.94f;
    float shakeMag_ = 0.0f, shakeTime_ = 0.0f, shakeDuration_ = 0.0f;
    float time_ = 0.0f;
    Vec2 shake_{0.0f, 0.0f};
    bool shakeEnabled_ = true;
};

} // namespace hca
