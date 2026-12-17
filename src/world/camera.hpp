#pragma once

#include "engine/config.hpp"
#include "world/level.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace saw {

struct GameCamera {
    float x = 0.0f;
    float y = 0.0f;
    float lookAhead = 0.0f;
    float shakeTimer = 0.0f;
    float shakeIntensity = 0.0f;
    bool shakeEnabled = true;

    void SnapTo(Vector2 target, const Level& level) {
        x = target.x - VIRTUAL_W * 0.5f;
        y = target.y - VIRTUAL_H * 0.5f;
        lookAhead = 0.0f;
        ClampToLevel(level);
    }

    void AddShake(float duration, float intensity) {
        shakeTimer = std::max(shakeTimer, duration);
        shakeIntensity = std::max(shakeIntensity, intensity);
    }

    void Update(Vector2 target, int facingDir, const Level& level, float dt) {
        const float desiredLook = static_cast<float>(facingDir) * 32.0f;
        lookAhead += (desiredLook - lookAhead) * std::min(1.0f, dt * 4.5f);

        const float desiredX = target.x + lookAhead - VIRTUAL_W * 0.5f;
        const float desiredY = target.y - VIRTUAL_H * 0.54f;

        x += (desiredX - x) * std::min(1.0f, dt * 8.5f);
        y += (desiredY - y) * std::min(1.0f, dt * 6.5f);

        ClampToLevel(level);

        if (shakeEnabled && shakeTimer > 0.0f) {
            shakeTimer = std::max(0.0f, shakeTimer - dt);
        }
    }

    void GetRenderOffset(float& outX, float& outY) const {
        float sx = 0.0f;
        float sy = 0.0f;
        if (shakeEnabled && shakeTimer > 0.0f) {
            sx = (static_cast<float>(std::rand() % 201) / 100.0f - 1.0f) * shakeIntensity;
            sy = (static_cast<float>(std::rand() % 201) / 100.0f - 1.0f) * shakeIntensity;
        }
        outX = std::round(x + sx);
        outY = std::round(y + sy);
    }

private:
    void ClampToLevel(const Level& level) {
        const float maxW = static_cast<float>(level.PixelWidth());
        const float maxH = static_cast<float>(level.PixelHeight());

        if (maxW <= VIRTUAL_W) {
            x = (maxW - VIRTUAL_W) * 0.5f;
        } else {
            x = std::clamp(x, 0.0f, maxW - VIRTUAL_W);
        }

        if (maxH <= VIRTUAL_H) {
            y = (maxH - VIRTUAL_H) * 0.5f;
        } else {
            y = std::clamp(y, 0.0f, maxH - VIRTUAL_H);
        }
    }
};

} // namespace saw
