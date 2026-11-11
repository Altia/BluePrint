/*!
*\file vss_provider.cpp
*\brief DashboardVssClient.handleSignalUpdates, case for case
*
* Each case accepts the value only in the Datapoint type the Dart code tests
* for (hasFloat(), hasUint32(), ...) and ignores it otherwise, as Flutter does.
*/
#include "vss_provider.h"

#include "vss_path.h"

#include <cstdio>

typedef VssValue::Kind Kind;

std::vector<std::string> VssProvider::signals()
{
    // The list in vss_provider.dart, exactly. It leaves out
    // Vehicle.TraveledDistance although handleSignalUpdates has a case for it,
    // so the Flutter cluster's odometer stays at its initial 888000; kept so
    // the two clusters match. Add VSSPath::vehicleTraveledDistance here to
    // drive it.
    return {
        VSSPath::vehicleSpeed,
        VSSPath::vehicleEngineRPM,
        VSSPath::vehicleFuelLevel,
        VSSPath::vehicleCoolantTemp,
        VSSPath::vehicleAmbientAirTemperature,
        VSSPath::vehicleLeftIndicator,
        VSSPath::vehicleRightIndicator,
        VSSPath::vehicleHazardLightOn,
        VSSPath::vehicleHighBeamOn,
        VSSPath::vehicleLowBeamOn,
        VSSPath::vehicleSelectedGear,
        VSSPath::vehiclePerformanceMode,
        VSSPath::vehicleParkingLightOn,
        VSSPath::vehicleTrunkLocked,
        VSSPath::vehicleTrunkOpen,
        VSSPath::vehicleServiceDue,
        VSSPath::vehicleCruiseControlError,
        VSSPath::vehicleCruiseControlSpeedSet,
        VSSPath::vehicleCruiseControlActive,
        VSSPath::vehicleBatteryChargingStatus,
        VSSPath::vehicleDistanceUnit,
        VSSPath::vehicleTemperatureUnit,
        VSSPath::steeringCruiseEnable,
        VSSPath::steeringCruiseSet,
        VSSPath::steeringCruiseResume,
        VSSPath::steeringCruiseCancel,
        VSSPath::steeringInfo,
        VSSPath::steeringLaneDepWarn,
    };
}

const char* VssProvider::numToGear(int64_t number)
{
    switch(number)
    {
    case -1:  return "R";
    case 0:   return "N";
    case 126: return "P";
    case 127: return "D";
    default:  return NULL;
    }
}

void VssProvider::handleSignalUpdate(const std::string& path, const VssValue& v)
{
    VehicleStatus& s = m_status;
    const bool isBool = (v.kind == Kind::Bool);

    // Steering wheel switches are presses (events): a value the databroker
    // re-sends on a resubscribe is the last press again, and acting on it
    // would toggle Info, LaneDepartureWarning or CruiseEnable a second time.
    // vss_client.dart never resubscribes, so this only guards the feeder's
    // reconnect; the first subscription still acts on current values, as
    // Flutter does.
    if(v.resent &&
       ((path == VSSPath::steeringCruiseEnable) || (path == VSSPath::steeringCruiseSet) ||
        (path == VSSPath::steeringCruiseResume) || (path == VSSPath::steeringCruiseCancel) ||
        (path == VSSPath::steeringInfo) || (path == VSSPath::steeringLaneDepWarn)))
    {
        return;
    }

    if(path == VSSPath::vehicleSpeed)
    {
        if(v.kind == Kind::Float) s.update("speed", StatusValue::ofDouble(v.d));
    }
    else if(path == VSSPath::vehicleEngineRPM)
    {
        if(v.kind == Kind::Uint32) s.update("rpm", StatusValue::ofInt(static_cast<int32_t>(v.u)));
    }
    else if(path == VSSPath::vehicleFuelLevel)
    {
        if(v.kind == Kind::Uint32) s.update("fuelLevel", StatusValue::ofDouble(static_cast<double>(v.u)));
    }
    else if(path == VSSPath::vehicleCoolantTemp)
    {
        if(v.kind == Kind::Float) s.update("coolantTemp", StatusValue::ofDouble(v.d));
    }
    else if(path == VSSPath::vehicleAmbientAirTemperature)
    {
        if(v.kind == Kind::Float) s.update("ambientAirTemp", StatusValue::ofDouble(v.d));
    }
    else if(path == VSSPath::vehicleLeftIndicator)
    {
        if(isBool) s.update("isLeftIndicator", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleRightIndicator)
    {
        if(isBool) s.update("isRightIndicator", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleHighBeamOn)
    {
        // high beam on turns low beam off
        if(isBool)
        {
            s.update("isHighBeam", StatusValue::ofBool(v.b));
            if(v.b) s.update("isLowBeam", StatusValue::ofBool(false));
        }
    }
    else if(path == VSSPath::vehicleParkingLightOn)
    {
        if(isBool) s.update("isParkingOn", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleLowBeamOn)
    {
        // low beam on turns high beam off
        if(isBool)
        {
            s.update("isLowBeam", StatusValue::ofBool(v.b));
            if(v.b) s.update("isHighBeam", StatusValue::ofBool(false));
        }
    }
    else if(path == VSSPath::vehicleHazardLightOn)
    {
        if(isBool) s.update("isHazardLightOn", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleSelectedGear)
    {
        // update(selectedGear: null) leaves the gear as it was
        if(v.kind == Kind::Int32)
        {
            const char* gear = numToGear(v.i);
            if(gear != NULL) s.update("selectedGear", StatusValue::ofString(gear));
        }
    }
    else if(path == VSSPath::vehiclePerformanceMode)
    {
        if(v.kind == Kind::String) s.update("performanceMode", StatusValue::ofString(v.s));
    }
    else if(path == VSSPath::vehicleTraveledDistance)
    {
        if(v.kind == Kind::Uint32) s.update("traveledDistance", StatusValue::ofInt(static_cast<int32_t>(v.u)));
    }
    else if(path == VSSPath::vehicleTrunkLocked)
    {
        if(isBool) s.update("isTrunkLocked", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleTrunkOpen)
    {
        if(isBool) s.update("isTrunkOpen", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleServiceDue)
    {
        if(isBool) s.update("isServiceDue", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleCruiseControlError)
    {
        if(isBool) s.update("isCruiseControlError", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleCruiseControlSpeedSet)
    {
        if(v.kind == Kind::Float) s.update("cruiseControlSpeed", StatusValue::ofDouble(v.d));
    }
    else if(path == VSSPath::vehicleCruiseControlActive)
    {
        if(isBool) s.update("isCruiseControlActive", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleBatteryChargingStatus)
    {
        if(isBool) s.update("isBatteryCharging", StatusValue::ofBool(v.b));
    }
    else if(path == VSSPath::vehicleDistanceUnit)
    {
        if(v.kind == Kind::String)
            s.update("distanceUnit", StatusValue::ofString((v.s == "MILES") ? "miles" : "kilometers"));
    }
    else if(path == VSSPath::vehicleTemperatureUnit)
    {
        if(v.kind == Kind::String)
            s.update("temperatureUnit", StatusValue::ofString((v.s == "F") ? "fahrenheit" : "celsius"));
    }
    // Steering wheel switches: presses (true) toggle or latch state
    else if(path == VSSPath::steeringCruiseEnable)
    {
        if(isBool && v.b)
        {
            if(s.getBool("isSteeringCruiseEnable"))
            {
                s.update("isSteeringCruiseEnable", StatusValue::ofBool(false));
                s.update("isSteeringCruiseSet", StatusValue::ofBool(false));
            }
            else
            {
                s.update("isSteeringCruiseEnable", StatusValue::ofBool(true));
            }
        }
    }
    else if((path == VSSPath::steeringCruiseSet) || (path == VSSPath::steeringCruiseResume))
    {
        if(isBool && v.b && s.getBool("isSteeringCruiseEnable"))
            s.update("isSteeringCruiseSet", StatusValue::ofBool(true));
    }
    else if(path == VSSPath::steeringCruiseCancel)
    {
        if(isBool && v.b) s.update("isSteeringCruiseSet", StatusValue::ofBool(false));
    }
    else if(path == VSSPath::steeringInfo)
    {
        if(isBool && v.b) s.update("isSteeringInfo", StatusValue::ofBool(!s.getBool("isSteeringInfo")));
    }
    else if(path == VSSPath::steeringLaneDepWarn)
    {
        if(isBool && v.b)
            s.update("isSteeringLaneWarning", StatusValue::ofBool(!s.getBool("isSteeringLaneWarning")));
    }
    else
    {
        (void)std::fprintf(stderr, "feeder: ERROR: Unexpected path %s\n", path.c_str());
    }
}
