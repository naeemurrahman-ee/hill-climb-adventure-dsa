#include "Camera.h"

namespace hca {

void Camera::reset(const Vec2& focus) {
    pos_ = {focus.x + 1.0f, focus.y + 2.0f};
    zoom_ = 0.94f;
    shakeTime_ = 0.0f;
    shake_ = {0.0f, 0.0f};
}

void Camera::addShake(float magnitudePixels, float duration) {
    if (!shakeEnabled_ || magnitudePixels <= 0.0f || duration <= 0.0f) return;
    if (magnitudePixels >= shakeMag_ || shakeTime_ <= 0.0f) {
        shakeMag_ = magnitudePixels;
        shakeDuration_ = duration;
        shakeTime_ = duration;
    }
}

void Camera::update(float dt, const Vec2& focus, const Vec2& velocity, bool grounded) {
    time_ += dt;
    const float speed = velocity.length();
    Vec2 target;
    target.x = focus.x + clampf(velocity.x * 0.30f, -1.6f, 4.2f);
    target.y = focus.y + 2.15f + clampf(std::fabs(velocity.y) * 0.045f, 0.0f, 0.9f);
    if (!grounded) target.y += 0.45f;
    float targetZoom = 0.95f - clampf(speed / 26.0f, 0.0f, 1.0f) * 0.13f;
    if (!grounded) targetZoom -= 0.025f;

    pos_.x += (target.x - pos_.x) * expSmooth(4.2f, dt);
    pos_.y += (target.y - pos_.y) * expSmooth(3.1f, dt);
    zoom_ += (targetZoom - zoom_) * expSmooth(2.0f, dt);

    if (shakeTime_ > 0.0f) {
        shakeTime_ = std::max(0.0f, shakeTime_ - dt);
        const float k = shakeTime_ / std::max(0.001f, shakeDuration_);
        const float amp = shakeMag_ * k * k;
        shake_.x = (std::sin(time_ * 97.0f) + std::sin(time_ * 61.0f + 1.7f) * 0.55f) * amp;
        shake_.y = (std::cos(time_ * 83.0f) + std::sin(time_ * 47.0f + 0.4f) * 0.55f) * amp;
    } else {
        shake_ = {0.0f, 0.0f};
        shakeMag_ = 0.0f;
    }
}

Vec2 Camera::worldToScreen(const Vec2& world) const {
    const float s = scale();
    return {px() + (world.x - pos_.x) * s, py() - (world.y - pos_.y) * s};
}

Vec2 Camera::screenToWorld(const Vec2& screen) const {
    const float s = scale();
    return {pos_.x + (screen.x - px()) / s, pos_.y - (screen.y - py()) / s};
}

} // namespace hca
