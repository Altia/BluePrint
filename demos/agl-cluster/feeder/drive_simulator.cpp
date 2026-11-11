/*!
*\file drive_simulator.cpp
*\brief DriveSimulator: a simulated drive cycle, as VSS updates
*/
#include "drive_simulator.h"

#include "vss_path.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

namespace
{

enum class Indicator { None, Left, Right, Hazard };

struct Leg
{
    double    speed;    // target km/h
    double    rpm;      // target rpm
    double    secs;     // seconds to reach it
    Indicator indicator;
};

// The drive cycle, 43 s in all; each leg ramps linearly to its targets
const Leg profile[] =
{
    {   0.0,  800.0, 3.0, Indicator::None },     // idle
    {  50.0, 2500.0, 6.0, Indicator::None },     // pull away
    {  80.0, 3000.0, 5.0, Indicator::None },
    {  80.0, 2200.0, 4.0, Indicator::Left },     // cruise, lane change left
    { 110.0, 3800.0, 6.0, Indicator::None },     // motorway
    { 110.0, 2600.0, 5.0, Indicator::None },
    {  60.0, 1800.0, 5.0, Indicator::Right },    // exit, signal right
    {  30.0, 1500.0, 4.0, Indicator::None },
    {   0.0,  800.0, 5.0, Indicator::Hazard },   // stop with hazards
};

const char* indicatorName(Indicator i)
{
    switch(i)
    {
    case Indicator::Left:   return "left";
    case Indicator::Right:  return "right";
    case Indicator::Hazard: return "hazard";
    default:                return "";
    }
}

} // end anonymous namespace

DriveSimulator::DriveSimulator(VssQueue& queue, double rate)
    : m_queue(queue), m_rate(rate), m_stop(false)
{
}

DriveSimulator::~DriveSimulator()
{
    stop();
}

void DriveSimulator::start()
{
    m_stop = false;
    m_thread = std::thread(&DriveSimulator::run, this);
}

void DriveSimulator::stop()
{
    m_stop = true;
    if(m_thread.joinable())
    {
        m_thread.join();
    }
}

void DriveSimulator::run()
{
    const std::chrono::microseconds period(static_cast<long long>(1e6 / m_rate));
    double speed = 0.0;
    double rpm = 800.0;
    double fuel = 80.0;

    (void)std::printf("feeder: simulating a drive cycle at %g Hz\n", m_rate);

    std::chrono::steady_clock::time_point next = std::chrono::steady_clock::now();
    while(!m_stop)
    {
        for(const Leg& leg : profile)
        {
            const int steps = std::max(1, static_cast<int>(leg.secs * m_rate));
            const double ds = (leg.speed - speed) / steps;
            const double dr = (leg.rpm - rpm) / steps;

            for(int n = 0; (n < steps) && !m_stop; ++n)
            {
                speed = std::max(0.0, speed + ds);
                rpm   = std::max(0.0, rpm + dr);
                fuel  = std::max(5.0, fuel - 0.002);

                // what the DBC feeder delivers: speed to 0.01, rpm and fuel
                // into the VSS uint8 / uint16 datapoints
                m_queue.push(VSSPath::vehicleSpeed,
                             VssValue::ofFloat(static_cast<float>(std::round(speed * 100.0) / 100.0)));
                m_queue.push(VSSPath::vehicleEngineRPM,
                             VssValue::ofUint32(static_cast<uint32_t>(std::lround(rpm))));
                m_queue.push(VSSPath::vehicleFuelLevel,
                             VssValue::ofUint32(static_cast<uint32_t>(std::lround(fuel))));
                m_queue.push(VSSPath::vehicleLeftIndicator,  VssValue::ofBool(leg.indicator == Indicator::Left));
                m_queue.push(VSSPath::vehicleRightIndicator, VssValue::ofBool(leg.indicator == Indicator::Right));
                m_queue.push(VSSPath::vehicleHazardLightOn,  VssValue::ofBool(leg.indicator == Indicator::Hazard));

                next += period;
                std::this_thread::sleep_until(next);
            }
            if(m_stop)
            {
                break;
            }
            (void)std::printf("feeder:   %5.1f km/h  %6.0f rpm  fuel %4.1f%%  %s\n",
                              speed, rpm, fuel, indicatorName(leg.indicator));
        }
    }
}
