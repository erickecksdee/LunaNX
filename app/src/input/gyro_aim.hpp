// Gyro aiming, added in the erickecksdee fork of LunaNX (GPL-3.0, like the rest of the app).
//
// Plain math with no console calls, so tests/gyro_aim_test.cpp can check it on a PC.

#pragma once

#include "input/luna_input_encoder.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace lunanx::input
{

struct Vec3
{
    float x = 0, y = 0, z = 0;
};

// How far the player turned since the last frame, in degrees.
struct GyroTurn
{
    float right = 0;   // positive: turned to the right
    float up = 0;      // positive: tilted up
    float seconds = 0; // time covered by the samples
};

// Turns motion samples into left/right and up/down movement. The console reports x to the
// right, y away from the player and z up when it lies flat, in turns per second, and an
// acceleration of -1 on z at rest. Left/right is measured around gravity, so it feels the
// same whether the console is held flat or upright.
class GyroIntegrator
{
  public:
    void Reset()
    {
        up_ = {};
        has_up_ = false;
    }

    void Add(const Vec3& turns_per_second, const Vec3& acceleration, float seconds, GyroTurn& out)
    {
        if (!(seconds > 0.0f))
            return;
        seconds = std::min(seconds, 0.02f);
        UpdateUp(acceleration);

        const Vec3 rate {turns_per_second.x * 360.0f, turns_per_second.y * 360.0f, turns_per_second.z * 360.0f};
        const float left = rate.x * up_.x + rate.y * up_.y + rate.z * up_.z;
        // Very slow movement is hand tremor or sensor drift: fade it out instead of cutting it.
        const float speed = std::sqrt(left * left + rate.x * rate.x);
        const float steady = std::min(1.0f, speed / kSteadyDegreesPerSecond);
        out.right -= left * steady * seconds;
        out.up += rate.x * steady * seconds;
        out.seconds += seconds;
    }

  private:
    static constexpr float kSteadyDegreesPerSecond = 1.5f;

    void UpdateUp(const Vec3& acceleration)
    {
        const float length = std::sqrt(acceleration.x * acceleration.x + acceleration.y * acceleration.y +
                                       acceleration.z * acceleration.z);
        // Free fall or a hard shake says nothing about gravity.
        if (length < 0.5f || length > 1.5f)
        {
            if (!has_up_)
                up_ = {0, 0, 1};
            return;
        }
        const Vec3 now {-acceleration.x / length, -acceleration.y / length, -acceleration.z / length};
        if (!has_up_)
        {
            up_ = now;
            has_up_ = true;
            return;
        }
        constexpr float kBlend = 0.05f;
        Vec3 mixed {up_.x + (now.x - up_.x) * kBlend, up_.y + (now.y - up_.y) * kBlend,
                    up_.z + (now.z - up_.z) * kBlend};
        const float size = std::sqrt(mixed.x * mixed.x + mixed.y * mixed.y + mixed.z * mixed.z);
        if (size > 0.001f)
            up_ = {mixed.x / size, mixed.y / size, mixed.z / size};
    }

    Vec3 up_ {0, 0, 1};
    bool has_up_ = false;
};

// Whole mouse pixels for a turn; the fraction left over goes to the next frame, so slow
// movement is not lost.
class GyroMouse
{
  public:
    // At 100 %, one degree is 18 pixels.
    static constexpr float kPixelsPerDegree = 18.0f;

    void Reset() { rest_x_ = rest_y_ = 0; }

    bool Move(const GyroTurn& turn, int percent, int& dx, int& dy)
    {
        const float scale = kPixelsPerDegree * static_cast<float>(percent) / 100.0f;
        rest_x_ += turn.right * scale;
        rest_y_ -= turn.up * scale; // the mouse counts down as positive
        dx = static_cast<int>(rest_x_);
        dy = static_cast<int>(rest_y_);
        rest_x_ -= static_cast<float>(dx);
        rest_y_ -= static_cast<float>(dy);
        return dx != 0 || dy != 0;
    }

  private:
    float rest_x_ = 0, rest_y_ = 0;
};

// Adds the turn to the right stick: the faster the turn, the further the stick. At 100 %,
// 200 degrees per second pushes it all the way.
inline GamepadState GyroAsRightStick(GamepadState state, const GyroTurn& turn, int percent)
{
    if (!(turn.seconds > 0.0f))
        return state;
    constexpr float kFullDegreesPerSecond = 200.0f;
    // Games ignore small pushes: start past a usual dead zone when the stick itself is at rest.
    constexpr float kDeadZone = 0.10f, kFadeIn = 0.02f;
    constexpr float kMax = 32767.0f;
    const float scale = static_cast<float>(percent) / 100.0f / kFullDegreesPerSecond / turn.seconds;
    float x = turn.right * scale, y = turn.up * scale;
    const float push = std::sqrt(x * x + y * y);
    if (push < 0.0005f)
        return state;
    if (state.right_x == 0 && state.right_y == 0)
    {
        const float start = kDeadZone * std::min(1.0f, push / kFadeIn);
        const float wanted = std::min(1.0f, start + push * (1.0f - kDeadZone));
        x *= wanted / push;
        y *= wanted / push;
    }
    const auto add = [kMax](std::int16_t axis, float amount) {
        const float sum = static_cast<float>(axis) + amount * kMax;
        return static_cast<std::int16_t>(std::lround(std::clamp(sum, -kMax, kMax)));
    };
    state.right_x = add(state.right_x, x);
    state.right_y = add(state.right_y, y);
    return state;
}

} // namespace lunanx::input
