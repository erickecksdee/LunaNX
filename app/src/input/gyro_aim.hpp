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
// 90 degrees per second pushes it all the way. Shooters ignore the first part of the stick
// and then turn very slowly for small pushes, so an ordinary turn of the wrists (10 to 40
// degrees per second) has to start past that part and rise quickly.
inline GamepadState GyroAsRightStick(GamepadState state, const GyroTurn& turn, int percent)
{
    if (!(turn.seconds > 0.0f))
        return state;
    constexpr float kFullDegreesPerSecond = 90.0f;
    constexpr float kDeadZone = 0.25f, kCurve = 0.6f;
    // Below the first speed the hands are only holding the console; from the second on the
    // push is whole.
    constexpr float kStill = 2.0f, kMoving = 6.0f;
    constexpr float kMax = 32767.0f;
    const float speed = std::sqrt(turn.right * turn.right + turn.up * turn.up) / turn.seconds;
    if (speed <= kStill)
        return state;
    const float ramp = std::min(1.0f, (speed - kStill) / (kMoving - kStill));
    const float push = std::min(1.0f, speed * static_cast<float>(percent) / 100.0f / kFullDegreesPerSecond);
    // With the stick already pushed, the game is past its dead zone.
    const float start = state.right_x == 0 && state.right_y == 0 ? kDeadZone : 0.0f;
    const float amount = ramp * (start + (1.0f - start) * std::pow(push, kCurve));
    const float per_degree = amount / (speed * turn.seconds);
    const auto add = [kMax](std::int16_t axis, float part) {
        const float sum = static_cast<float>(axis) + part * kMax;
        return static_cast<std::int16_t>(std::lround(std::clamp(sum, -kMax, kMax)));
    };
    state.right_x = add(state.right_x, turn.right * per_degree);
    state.right_y = add(state.right_y, turn.up * per_degree);
    return state;
}

} // namespace lunanx::input
