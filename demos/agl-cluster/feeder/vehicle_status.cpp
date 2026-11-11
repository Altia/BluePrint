/*!
*\file vehicle_status.cpp
*\brief VehicleStatus: the cluster state the feeder mirrors into the design
*/
#include "vehicle_status.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace
{

/// @brief Field names without a dot live in vehicleStatus; "clock.x" is its own Data
std::string dataPath(const char* name)
{
    return (std::strchr(name, '.') != NULL) ? std::string(name) : (std::string("vehicleStatus.") + name);
}

} // end anonymous namespace

bool StatusValue::operator==(const StatusValue& rhs) const
{
    bool ret = false;

    if(type == rhs.type)
    {
        switch(type)
        {
        case Type::Bool:   ret = (b == rhs.b); break;
        case Type::Int:    ret = (i == rhs.i); break;
        // the design keeps reals to about 13 digits
        case Type::Double: ret = (std::fabs(d - rhs.d) <= (1e-9 * (1.0 + std::fabs(d)))); break;
        case Type::String: ret = (s == rhs.s); break;
        }
    }

    return ret;
}

std::string StatusValue::toString() const
{
    char buf[64];

    switch(type)
    {
    case Type::Bool:   return b ? "true" : "false";
    case Type::Int:    (void)std::snprintf(buf, sizeof(buf), "%d", i); return buf;
    case Type::Double: (void)std::snprintf(buf, sizeof(buf), "%g", d); return buf;
    case Type::String: return "\"" + s + "\"";
    }

    return "";
}

VehicleStatus::VehicleStatus()
{
    struct Init { const char* name; StatusValue value; };

    // VehicleStatusNotifier._initialValue
    const Init init[] =
    {
        { "speed",                  StatusValue::ofDouble(140) },
        { "rpm",                    StatusValue::ofInt(7000) },
        { "fuelLevel",              StatusValue::ofDouble(90) },
        { "coolantTemp",            StatusValue::ofDouble(90) },
        { "isLeftIndicator",        StatusValue::ofBool(false) },
        { "isRightIndicator",       StatusValue::ofBool(false) },
        { "selectedGear",           StatusValue::ofString("P") },
        { "performanceMode",        StatusValue::ofString("normal") },
        { "isHazardLightOn",        StatusValue::ofBool(false) },
        { "isHighBeam",             StatusValue::ofBool(true) },
        { "isLowBeam",              StatusValue::ofBool(false) },
        { "isParkingOn",            StatusValue::ofBool(true) },
        { "traveledDistance",       StatusValue::ofInt(888000) },
        { "ambientAirTemp",         StatusValue::ofDouble(25) },
        { "cruiseControlSpeed",     StatusValue::ofDouble(60) },
        { "isCruiseControlActive",  StatusValue::ofBool(false) },
        { "isCruiseControlError",   StatusValue::ofBool(false) },
        { "isServiceDue",           StatusValue::ofBool(false) },
        { "isTrunkLocked",          StatusValue::ofBool(true) },
        { "isTrunkOpen",            StatusValue::ofBool(false) },
        { "isBatteryCharging",      StatusValue::ofBool(true) },
        { "distanceUnit",           StatusValue::ofString("kilometers") },
        { "temperatureUnit",        StatusValue::ofString("celsius") },
        { "isSteeringCruiseEnable", StatusValue::ofBool(false) },
        { "isSteeringCruiseSet",    StatusValue::ofBool(false) },
        { "isSteeringCruiseResume", StatusValue::ofBool(false) },
        { "isSteeringCruiseCancel", StatusValue::ofBool(false) },
        { "isSteeringInfo",         StatusValue::ofBool(false) },
        { "isSteeringLaneWarning",  StatusValue::ofBool(false) },
        // clockProvider
        { "clock.weekday",          StatusValue::ofString("Monday") },
        { "clock.hour",             StatusValue::ofInt(0) },
        { "clock.minute",           StatusValue::ofInt(0) },
    };

    for(const Init& f : init)
    {
        StatusField field;
        field.path  = dataPath(f.name);
        field.value = f.value;
        m_fields.push_back(field);
    }

    updateClock();
}

StatusField* VehicleStatus::find(const char* name)
{
    const std::string path = dataPath(name);

    for(StatusField& f : m_fields)
    {
        if(f.path == path)
        {
            return &f;
        }
    }

    return NULL;
}

const StatusField* VehicleStatus::find(const char* name) const
{
    return const_cast<VehicleStatus*>(this)->find(name);
}

StatusField* VehicleStatus::byPath(const std::string& path)
{
    for(StatusField& f : m_fields)
    {
        if(f.path == path)
        {
            return &f;
        }
    }

    return NULL;
}

void VehicleStatus::update(const char* name, const StatusValue& value)
{
    StatusField* f = find(name);

    if(f == NULL)
    {
        (void)std::fprintf(stderr, "feeder: no status field %s\n", name);
    }
    else if(f->value != value)
    {
        f->value = value;
        f->dirty = true;
    }
}

bool VehicleStatus::getBool(const char* name) const
{
    const StatusField* f = find(name);
    return (f != NULL) && (f->value.type == StatusValue::Type::Bool) && f->value.b;
}

std::string VehicleStatus::getString(const char* name) const
{
    const StatusField* f = find(name);
    return ((f != NULL) && (f->value.type == StatusValue::Type::String)) ? f->value.s : std::string();
}

void VehicleStatus::updateClock()
{
    // DateFormat('EEEE') in the default (en_US) locale
    static const char* const days[] =
        { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };

    const std::time_t now = std::time(NULL);
    std::tm local;
#if defined(_WIN32)
    (void)localtime_s(&local, &now);
#else
    (void)localtime_r(&now, &local);
#endif

    update("clock.weekday", StatusValue::ofString(days[local.tm_wday]));
    update("clock.hour",    StatusValue::ofInt(local.tm_hour));
    update("clock.minute",  StatusValue::ofInt(local.tm_min));
}

void VehicleStatus::markAllDirty()
{
    for(StatusField& f : m_fields)
    {
        f.dirty = true;
    }
}
