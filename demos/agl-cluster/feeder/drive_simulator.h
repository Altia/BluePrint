/*!
*\file drive_simulator.h
*\brief A stand-in for the databroker when there is no AGL image: a 43 s
*       drive cycle at 20 Hz, emitted as the VSS updates kuksa-can-provider
*       makes of the AGL virtual car's CAN frames (agl-dbc)
*
* The signals it moves, by CAN message and signal:
*   Vehicle_Status_1 PT_VehicleSpeed -> Vehicle.Speed (float)
*   Vehicle_Status_2 PT_EngineSpeed  -> ...CombustionEngine.Speed (uint32)
*                    PT_FuelLevelPct -> ...FuelSystem.RelativeLevel (uint32)
*   Vehicle_Status_3 PT_LeftTurnOn / PT_RightTurnOn / PT_HazardOn
*                    -> ...DirectionIndicator.Left/Right.IsSignaling,
*                       ...Hazard.IsSignaling (bool)
*/
#pragma once

#include "vss_value.h"

#include <atomic>
#include <thread>

class DriveSimulator
{
public:
    explicit DriveSimulator(VssQueue& queue, double rate = 20.0);
    ~DriveSimulator();

    void start();
    void stop();

private:
    void run();

    VssQueue&         m_queue;
    double            m_rate;
    std::atomic<bool> m_stop;
    std::thread       m_thread;
};
