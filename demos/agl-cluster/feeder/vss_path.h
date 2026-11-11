/*!
*\file vss_path.h
*\brief The VSS paths the cluster uses -- a port of
*       lib/vehicle-signals/vss_path.dart
*/
#pragma once

namespace VSSPath
{

const char* const vehicleSpeed                  = "Vehicle.Speed";
const char* const vehicleEngineRPM              = "Vehicle.Powertrain.CombustionEngine.Speed";
const char* const vehicleFuelLevel              = "Vehicle.Powertrain.FuelSystem.RelativeLevel";
const char* const vehicleCoolantTemp            = "Vehicle.Powertrain.CombustionEngine.EngineCoolant.Temperature";
const char* const vehicleAmbientAirTemperature  = "Vehicle.Exterior.AirTemperature";
const char* const vehicleLeftIndicator          = "Vehicle.Body.Lights.DirectionIndicator.Left.IsSignaling";
const char* const vehicleRightIndicator         = "Vehicle.Body.Lights.DirectionIndicator.Right.IsSignaling";
// 0=Neutral, 1/2/..=Forward, -1/..=Reverse, 126=Park, 127=Drive
const char* const vehicleSelectedGear           = "Vehicle.Powertrain.Transmission.SelectedGear";
const char* const vehicleLowBeamOn              = "Vehicle.Body.Lights.Beam.Low.IsOn";
const char* const vehicleHighBeamOn             = "Vehicle.Body.Lights.Beam.High.IsOn";
const char* const vehicleParkingLightOn         = "Vehicle.Body.Lights.Parking.IsOn";
const char* const vehicleHazardLightOn          = "Vehicle.Body.Lights.Hazard.IsSignaling";
const char* const vehicleTraveledDistance       = "Vehicle.TraveledDistance";
const char* const vehicleTrunkLocked            = "Vehicle.Body.Trunk.Rear.IsLocked";
const char* const vehicleTrunkOpen              = "Vehicle.Body.Trunk.Rear.IsOpen";
// "normal", "sport", "economy", "snow", "rain"
const char* const vehiclePerformanceMode        = "Vehicle.Powertrain.Transmission.PerformanceMode";
const char* const vehicleServiceDue             = "Vehicle.Service.IsServiceDue";
const char* const vehicleCruiseControlError     = "Vehicle.ADAS.CruiseControl.IsError";
const char* const vehicleCruiseControlSpeedSet  = "Vehicle.ADAS.CruiseControl.SpeedSet";
const char* const vehicleCruiseControlActive    = "Vehicle.ADAS.CruiseControl.IsActive";
const char* const vehicleBatteryChargingStatus  = "Vehicle.Powertrain.TractionBattery.Charging.IsCharging";
const char* const steeringCruiseEnable          = "Vehicle.Cabin.SteeringWheel.Switches.CruiseEnable";
const char* const steeringCruiseSet             = "Vehicle.Cabin.SteeringWheel.Switches.CruiseSet";
const char* const steeringCruiseResume          = "Vehicle.Cabin.SteeringWheel.Switches.CruiseResume";
const char* const steeringCruiseCancel          = "Vehicle.Cabin.SteeringWheel.Switches.CruiseCancel";
const char* const steeringLaneDepWarn           = "Vehicle.Cabin.SteeringWheel.Switches.LaneDepartureWarning";
const char* const steeringInfo                  = "Vehicle.Cabin.SteeringWheel.Switches.Info";
const char* const vehicleDistanceUnit           = "Vehicle.Cabin.Infotainment.HMI.DistanceUnit";
const char* const vehicleTemperatureUnit        = "Vehicle.Cabin.Infotainment.HMI.TemperatureUnit";

} // end namespace VSSPath
