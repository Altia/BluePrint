/*!
*\file vehicle_status.h
*\brief The cluster's state -- a port of
*       lib/vehicle-signals/vehicle_status_provider.dart and the clock in
*       lib/provider.dart
*
* Flutter keeps VehicleStatus in a Riverpod StateNotifier and the widgets
* watch it. Here the feeder keeps the same state and BluePrintLink mirrors
* every field into the design's Data: field "speed" is vehicleStatus.speed,
* field "clock.hour" is clock.hour. Each field remembers whether the design
* has its current value yet.
*/
#pragma once

#include <cstdint>
#include <string>
#include <vector>

/// @brief A Data value as the design holds it
struct StatusValue
{
    enum class Type { Bool, Int, Double, String };

    Type        type = Type::Bool;
    bool        b = false;
    int32_t     i = 0;
    double      d = 0.0;
    std::string s;

    static StatusValue ofBool(bool v)                 { StatusValue r; r.type = Type::Bool;   r.b = v; return r; }
    static StatusValue ofInt(int32_t v)               { StatusValue r; r.type = Type::Int;    r.i = v; return r; }
    static StatusValue ofDouble(double v)             { StatusValue r; r.type = Type::Double; r.d = v; return r; }
    static StatusValue ofString(const std::string& v) { StatusValue r; r.type = Type::String; r.s = v; return r; }

    bool operator==(const StatusValue& rhs) const;
    bool operator!=(const StatusValue& rhs) const { return !(*this == rhs); }

    /// @brief For the log
    std::string toString() const;
};

/// @brief One field: its Data path in the design, value, and whether the
///        design still needs it written
struct StatusField
{
    std::string path;
    StatusValue value;
    bool        dirty = true;
};

/// @brief VehicleStatus plus the clock, with VehicleStatusNotifier's initial
///        values (they match vehicle_status_provider.abp and provider.abp)
class VehicleStatus
{
public:
    VehicleStatus();

    /// @brief state.copyWith(name: value): marks the field dirty if it changed
    void update(const char* name, const StatusValue& value);

    bool        getBool(const char* name) const;
    std::string getString(const char* name) const;

    /// @brief DateTime.now() into clock.weekday / clock.hour / clock.minute
    void updateClock();

    /// @brief Every field, for the link to write and watch
    std::vector<StatusField>& fields() { return m_fields; }

    /// @brief The field whose Data path is path, or NULL
    StatusField* byPath(const std::string& path);

    /// @brief Mark every field for writing, after a (re)connect
    void markAllDirty();

private:
    StatusField*       find(const char* name);
    const StatusField* find(const char* name) const;

    std::vector<StatusField> m_fields;
};
