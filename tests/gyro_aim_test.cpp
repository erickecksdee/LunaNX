// Directions, rates and leftovers of gyro aiming (app/src/input/gyro_aim.hpp).

#include "input/gyro_aim.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace lunanx::input;

namespace
{
int failures = 0;

void Check(bool ok, const char* what)
{
    if (ok)
        return;
    ++failures;
    std::printf("FAILED: %s\n", what);
}

bool Near(float a, float b, float margin) { return std::fabs(a - b) <= margin; }

// `rate` in turns per second for `samples` readings 5 ms apart.
GyroTurn Run(const Vec3& rate, const Vec3& acceleration, int samples)
{
    GyroIntegrator integrator;
    GyroTurn turn;
    for (int i = 0; i < samples; ++i)
        integrator.Add(rate, acceleration, 0.005f, turn);
    return turn;
}
} // namespace

int main()
{
    const Vec3 flat {0, 0, -1}, upright {0, -1, 0};

    // Flat, a quarter turn per second to the left (counterclockwise from above) for 1 s.
    auto turn = Run({0, 0, 0.25f}, flat, 200);
    Check(Near(turn.right, -90, 0.5f) && Near(turn.up, 0, 0.01f), "flat, turn left");
    turn = Run({0, 0, -0.25f}, flat, 200);
    Check(Near(turn.right, 90, 0.5f), "flat, turn right");
    Check(Near(turn.seconds, 1, 0.001f), "time covered");

    // Upright, the same turn is around the y axis of the console.
    turn = Run({0, 0.25f, 0}, upright, 200);
    Check(Near(turn.right, -90, 0.5f), "upright, turn left");
    // Rolling it like a steering wheel does not turn the view.
    turn = Run({0, 0, 0.25f}, upright, 200);
    Check(Near(turn.right, 0, 0.5f), "upright, roll ignored");

    turn = Run({0.25f, 0, 0}, flat, 200);
    Check(Near(turn.up, 90, 0.5f) && Near(turn.right, 0, 0.01f), "tilt up");

    // Sensor noise fades out, a real movement does not.
    turn = Run({0, 0, 0.0002f}, flat, 200);
    Check(std::fabs(turn.right) < 0.01f, "noise at rest");
    turn = Run({0, 0, -0.01f}, flat, 200);
    Check(Near(turn.right, 3.6f, 0.05f), "slow aim kept");

    // Broken samples change nothing.
    turn = Run({0, 0, 0.25f}, {0, 0, 0}, 1);
    Check(std::isfinite(turn.right), "free fall");

    // Mouse: right and down are positive, and fractions are kept.
    GyroMouse mouse;
    int dx = 0, dy = 0;
    Check(mouse.Move({1, 1, 0.016f}, 100, dx, dy) && dx == 18 && dy == -18, "mouse direction");
    mouse.Reset();
    int total = 0;
    for (int i = 0; i < 1000; ++i)
    {
        mouse.Move({0.01f, 0, 0.016f}, 100, dx, dy);
        total += dx;
    }
    Check(std::abs(total - 180) <= 1, "mouse fractions");

    // Stick: right and up are positive; it never overflows.
    GamepadState rest;
    auto pad = GyroAsRightStick(rest, {0.32f, 0, 0.016f}, 100); // 20 degrees per second
    Check(pad.right_x > 16000 && pad.right_x < 21000 && pad.right_y == 0, "a gentle turn is well past the dead zone");
    pad = GyroAsRightStick(rest, {0, 0.32f, 0.016f}, 100);
    Check(pad.right_y > 16000 && pad.right_x == 0, "stick up");
    pad = GyroAsRightStick(rest, {1.6f, 0, 0.016f}, 100); // 100 degrees per second
    Check(pad.right_x == 32767, "a fast turn is the edge");
    pad = GyroAsRightStick(rest, {0.024f, 0, 0.016f}, 400); // 1.5 degrees per second
    Check(pad == rest, "hands holding still");
    int last = 0;
    for (int speed = 2; speed <= 120; ++speed)
    {
        pad = GyroAsRightStick(rest, {static_cast<float>(speed) * 0.016f, 0, 0.016f}, 100);
        Check(pad.right_x >= last, "faster never pushes less");
        last = pad.right_x;
    }
    pad = GyroAsRightStick(rest, {100, -100, 0.016f}, 400);
    Check(pad.right_x > 20000 && pad.right_y < -20000, "stick at the edge");
    GamepadState full;
    full.right_x = 32767;
    pad = GyroAsRightStick(full, {100, 0, 0.016f}, 400);
    Check(pad.right_x == 32767, "no overflow");
    pad = GyroAsRightStick(rest, {}, 100);
    Check(pad == rest, "no samples, no change");
    pad = GyroAsRightStick(rest, {0, 0, 0.016f}, 100);
    Check(pad == rest, "at rest, no change");

    if (!failures)
        std::puts("gyro_aim_test: OK");
    return failures ? 1 : 0;
}
