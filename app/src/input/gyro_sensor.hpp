// Gyro aiming, added in the erickecksdee fork of LunaNX (GPL-3.0, like the rest of the app).

#pragma once

#include "input/gyro_aim.hpp"

#include <chrono>
#include <cstdint>

namespace lunanx::input
{

// The motion sensor of the controller in use: the console in handheld mode, a Pro
// Controller, or the right Joy-Con of a pair. Borealis starts these sensors with the app
// and stops them at the end; this class only reads them.
class GyroSensor
{
  public:
    // The movement since the last call; nothing after a pause, so the view never jumps.
    GyroTurn Poll(std::chrono::steady_clock::time_point now);

  private:
    enum class Source : std::uint8_t { None, Handheld, ProController, JoyConPair };

    static Source Find();
    void Use(Source source);

    Source source_ = Source::None;
    std::uint32_t handle_ = 0; // HidSixAxisSensorHandle::type_value
    std::uint64_t sample_ = 0;
    std::chrono::steady_clock::time_point polled_at_ {};
    GyroIntegrator integrator_;
};

} // namespace lunanx::input
