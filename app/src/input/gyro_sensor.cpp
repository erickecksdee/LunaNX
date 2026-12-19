// Gyro aiming, added in the erickecksdee fork of LunaNX (GPL-3.0, like the rest of the app).
// The marker below names the project this file belongs to; the build requires one per source.
#include "core/source_origin.hpp"
LUNANX_SOURCE_ORIGIN(ufa09253a92efade53d29, "fa09253a92efade53d29")

#include "input/gyro_sensor.hpp"

#include <algorithm>

#include <switch.h>

namespace lunanx::input
{
namespace
{
// A longer gap than this means the game was not being played (loading, on-screen keyboard).
constexpr std::chrono::milliseconds kPause {150};
// The console keeps the last 17 samples.
constexpr std::size_t kSamples = 16;
// delta_time counts nanoseconds; the sensors report about every 5 ms.
constexpr float kUsualSeconds = 0.005f;
} // namespace

GyroSensor::Source GyroSensor::Find()
{
    if (hidGetNpadStyleSet(HidNpadIdType_Handheld) & HidNpadStyleTag_NpadHandheld)
        return Source::Handheld;
    const u32 styles = hidGetNpadStyleSet(HidNpadIdType_No1);
    if (styles & HidNpadStyleTag_NpadFullKey)
        return Source::ProController;
    if (styles & HidNpadStyleTag_NpadJoyDual)
        return Source::JoyConPair;
    return Source::None;
}

const char* GyroSensor::Name() const
{
    switch (source_)
    {
        case Source::Handheld: return "handheld";
        case Source::ProController: return "Pro Controller";
        case Source::JoyConPair: return "right Joy-Con";
        case Source::None: break;
    }
    return "none";
}

void GyroSensor::Use(Source source)
{
    source_ = source;
    sample_ = 0;
    integrator_.Reset();

    HidSixAxisSensorHandle handles[2] = {};
    Result result = 0;
    switch (source)
    {
        case Source::Handheld:
            result = hidGetSixAxisSensorHandles(handles, 1, HidNpadIdType_Handheld, HidNpadStyleTag_NpadHandheld);
            break;
        case Source::ProController:
            result = hidGetSixAxisSensorHandles(handles, 1, HidNpadIdType_No1, HidNpadStyleTag_NpadFullKey);
            break;
        case Source::JoyConPair:
            // The right Joy-Con is the second one.
            result = hidGetSixAxisSensorHandles(handles, 2, HidNpadIdType_No1, HidNpadStyleTag_NpadJoyDual);
            handles[0] = handles[1];
            break;
        case Source::None:
            return;
    }
    if (R_FAILED(result))
        source_ = Source::None;
    else
        handle_ = handles[0].type_value;
}

GyroTurn GyroSensor::Poll(std::chrono::steady_clock::time_point now)
{
    GyroTurn turn;
    const Source source = Find();
    if (source != source_)
        Use(source);
    const bool paused = now - polled_at_ > kPause;
    polled_at_ = now;
    if (source_ == Source::None)
        return turn;

    HidSixAxisSensorHandle handle = {};
    handle.type_value = handle_;
    HidSixAxisSensorState states[kSamples] = {};
    // Newest first.
    const std::size_t count = std::min(hidGetSixAxisSensorStates(handle, states, kSamples), kSamples);
    if (count == 0)
        return turn;
    // The first reading, or one after a pause or a sensor restart, only marks the place.
    if (paused || sample_ == 0 || states[0].sampling_number < sample_)
    {
        sample_ = states[0].sampling_number;
        return turn;
    }
    for (std::size_t i = count; i-- > 0;)
    {
        const HidSixAxisSensorState& state = states[i];
        if (state.sampling_number <= sample_)
            continue;
        sample_ = state.sampling_number;
        // The attributes are only reported, not trusted: borealis does not check them either.
        attributes_ = state.attributes;
        ++samples_;
        const float seconds = state.delta_time ? static_cast<float>(state.delta_time) / 1e9f : kUsualSeconds;
        integrator_.Add({state.angular_velocity.x, state.angular_velocity.y, state.angular_velocity.z},
                        {state.acceleration.x, state.acceleration.y, state.acceleration.z}, seconds, turn);
    }
    return turn;
}

} // namespace lunanx::input
