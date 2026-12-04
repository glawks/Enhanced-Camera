#pragma once
#include <algorithm>
#include <cmath>
namespace enhanced_camera {
constexpr int default_speed = 50;
constexpr int clamp_speed(int speed) noexcept { return std::clamp(speed, 1, 100); }
constexpr float multiplier(int speed) noexcept {
    const int v = clamp_speed(speed);
    return v <= 50 ? 0.25f + 0.75f * (v - 1) / 49.0f
                   : 1.0f + 2.0f * (v - 50) / 50.0f;
}
constexpr int stepped_speed(int current, int choice, int step) noexcept {
    return choice >= 0 && choice <= 2 ? clamp_speed(current + (choice - 1) * step) : current;
}
inline float scaled_turn(float turn, int speed) noexcept {
    if (!std::isfinite(turn) || speed == default_speed || turn == 0.0f) return turn;
    const float result = turn * multiplier(speed);
    return std::isfinite(result) ? result : turn;
}
}
