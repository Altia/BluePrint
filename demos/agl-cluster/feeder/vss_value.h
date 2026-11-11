/*!
*\file vss_value.h
*\brief One VSS datapoint value, and the queue the signal sources fill
*
* VssValue mirrors the scalar members of kuksa.val.v1.Datapoint's `value`
* oneof, so the provider can ask the same questions vss_provider.dart asks
* (hasFloat(), hasUint32(), hasBool_12(), ...). Arrays are not used by the
* cluster and are carried as None.
*/
#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

/// @brief The value of one VSS datapoint, typed as the databroker sent it
struct VssValue
{
    enum class Kind { None, String, Bool, Int32, Int64, Uint32, Uint64, Float, Double };

    Kind        kind = Kind::None;
    std::string s;
    bool        b = false;
    int64_t     i = 0;
    uint64_t    u = 0;
    double      d = 0.0;

    /// True for the current values the databroker re-sends when the feeder
    /// resubscribes after a lost connection: state, not a new event
    bool        resent = false;

    static VssValue ofString(const std::string& v) { VssValue r; r.kind = Kind::String; r.s = v; return r; }
    static VssValue ofBool(bool v)                 { VssValue r; r.kind = Kind::Bool;   r.b = v; return r; }
    static VssValue ofInt32(int32_t v)             { VssValue r; r.kind = Kind::Int32;  r.i = v; return r; }
    static VssValue ofInt64(int64_t v)             { VssValue r; r.kind = Kind::Int64;  r.i = v; return r; }
    static VssValue ofUint32(uint32_t v)           { VssValue r; r.kind = Kind::Uint32; r.u = v; return r; }
    static VssValue ofUint64(uint64_t v)           { VssValue r; r.kind = Kind::Uint64; r.u = v; return r; }
    static VssValue ofFloat(float v)               { VssValue r; r.kind = Kind::Float;  r.d = v; return r; }
    static VssValue ofDouble(double v)             { VssValue r; r.kind = Kind::Double; r.d = v; return r; }
};

/// @brief One update: the VSS path and its new value
typedef std::pair<std::string, VssValue> VssUpdate;

/// @brief Updates handed from a source thread (the KUKSA subscription, the
///        drive simulator) to the main thread, which owns the client API
class VssQueue
{
public:
    void push(const std::string& path, const VssValue& value)
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_updates.emplace_back(path, value);
    }

    /// @brief Take everything queued so far, oldest first
    std::vector<VssUpdate> drain()
    {
        std::vector<VssUpdate> ret;
        std::lock_guard<std::mutex> lock(m_mutex);
        ret.swap(m_updates);
        return ret;
    }

private:
    std::mutex             m_mutex;
    std::vector<VssUpdate> m_updates;
};
