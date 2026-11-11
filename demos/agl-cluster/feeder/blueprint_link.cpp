/*!
*\file blueprint_link.cpp
*\brief BluePrintLink: VehicleStatus -> vehicleStatus.* / clock.* in the design
*/
#include "blueprint_link.h"

#include "hmi/client.h"
#include "hmi/api.h"
#include "db/database.h"
#include "db/variant.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{

DB::Variant toVariant(const StatusValue& v)
{
    switch(v.type)
    {
    case StatusValue::Type::Bool:   return DB::Variant(v.b);
    case StatusValue::Type::Int:    return DB::Variant(static_cast<int32_t>(v.i));
    case StatusValue::Type::Double: return DB::Variant(static_cast<float64_t>(v.d));
    case StatusValue::Type::String: return DB::Variant(v.s.c_str());
    }
    return DB::Variant();
}

/// @brief Does the design's value already equal what the feeder holds?
bool sameValue(const StatusValue& mine, const DB::Variant& theirs)
{
    switch(mine.type)
    {
    case StatusValue::Type::Bool:
        return !theirs.isString() && !theirs.isNothing() && (theirs.asBool() == mine.b);
    case StatusValue::Type::Int:
    case StatusValue::Type::Double:
    {
        if(!theirs.isNumeric())
        {
            return false;
        }
        const double want = (mine.type == StatusValue::Type::Int) ? mine.i : mine.d;
        return std::fabs(theirs.asDouble() - want) <= (1e-6 * (1.0 + std::fabs(want)));
    }
    case StatusValue::Type::String:
        return theirs.isString() && (std::strcmp(theirs.asCString(), mine.s.c_str()) == 0);
    }
    return false;
}

} // end anonymous namespace

BluePrintLink::BluePrintLink(const std::string& host, int port, VehicleStatus& status)
    : m_host(host), m_port(port), m_status(status), m_wasConnected(false), m_warnedConnect(false),
      m_warnedDenied(false), m_lost(false),
      m_nextConnect(std::chrono::steady_clock::now()), m_nextResolve(std::chrono::steady_clock::now())
{
}

bool BluePrintLink::connected() const
{
    return HMI::Client::connected();
}

bool BluePrintLink::tryConnect()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    if(now < m_nextConnect)
    {
        return false;
    }
    m_nextConnect = now + std::chrono::seconds(1);

    if(!HMI::Client::connect(m_host.c_str(), m_port))
    {
        // Once per outage: the first failure (blueprint not running, wrong
        // port) as well as a lost connection, not every second while retrying
        if(!m_warnedConnect)
        {
            (void)std::fprintf(stderr, "feeder: blueprint at %s:%d: %s; retrying\n",
                               m_host.c_str(), m_port, HMI::Client::lastError());
            m_warnedConnect = true;
        }
        m_wasConnected = false;
        return false;
    }

    (void)std::printf("feeder: connected to blueprint at %s:%d\n", m_host.c_str(), m_port);
    m_wasConnected = true;
    m_warnedConnect = false;
    m_warnedDenied = false;
    m_nextResolve = now;
    return true;
}

void BluePrintLink::resolveFields()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    if((m_props.size() == m_status.fields().size()) || (now < m_nextResolve))
    {
        return;
    }
    m_nextResolve = now + std::chrono::seconds(2);

    HMI::API& api = HMI::API::get();
    size_t missing = 0U;

    for(StatusField& f : m_status.fields())
    {
        if(m_props.count(f.path) != 0U)
        {
            continue;
        }

        DB::Variant v = api.db().resolveData(f.path.c_str(), api.rootInst());
        if(!v.isReference())
        {
            // a session opened before the design was has no root yet
            (void)HMI::Client::resolveRoot();
            v = api.db().resolveData(f.path.c_str(), api.rootInst());
        }
        if(!v.isReference())
        {
            ++missing;
            continue;
        }

        const DB::Property prop = v.asProperty();
        m_props[f.path] = prop;
        // The watch only lets the feeder re-assert a value the design
        // overwrote (a live reload); the field is still written without it
        if(!api.db().watchData(prop, &BluePrintLink::onChange, this))
        {
            (void)std::fprintf(stderr, "feeder: could not watch %s; changes made by the design will not be undone\n",
                               f.path.c_str());
        }
        f.dirty = true;
    }

    if(missing != 0U)
    {
        (void)std::fprintf(stderr, "feeder: %zu Data fields not found (is the agl-cluster design open?); retrying\n",
                           missing);
    }
}

void BluePrintLink::writeDirty()
{
    HMI::API& api = HMI::API::get();

    for(StatusField& f : m_status.fields())
    {
        if(!f.dirty)
        {
            continue;
        }
        std::map<std::string, DB::Property>::iterator it = m_props.find(f.path);
        if(it == m_props.end())
        {
            continue;
        }

        if(api.db().setData(it->second, toVariant(f.value)))
        {
            f.dirty = false;
        }
        else if(HMI::Client::connected())
        {
            // The client reports why only as text: "no such element" is the
            // reason hmi/client.h documents for a handle whose element an
            // edit removed (see lastError()). Update this if that wording changes
            const char* why = HMI::Client::lastError();
            if(std::strcmp(why, "no such element") == 0)
            {
                // an edit removed it; resolve it again
                m_props.erase(it);
            }
            else if(!m_warnedDenied)
            {
                // "not running" until the design runs; stays dirty
                (void)std::fprintf(stderr, "feeder: %s refused: %s\n", f.path.c_str(), why);
                m_warnedDenied = true;
            }
        }
        else
        {
            return;
        }
    }
}

void BluePrintLink::onChange(const DB::Property& prop, const DB::Variant& value, void* user)
{
    BluePrintLink* self = static_cast<BluePrintLink*>(user);

    for(std::map<std::string, DB::Property>::iterator it = self->m_props.begin(); it != self->m_props.end(); ++it)
    {
        if(it->second.id() == prop.id())
        {
            StatusField* f = self->m_status.byPath(it->first);
            if((f != NULL) && !sameValue(f->value, value))
            {
                f->dirty = true;
            }
            break;
        }
    }
}

void BluePrintLink::service()
{
    if(!HMI::Client::connected())
    {
        if(!m_props.empty())
        {
            (void)std::fprintf(stderr, "feeder: lost blueprint; reconnecting\n");
            m_props.clear();
            HMI::Client::disconnect();
        }
        if(m_wasConnected)
        {
            // Reconnect on the next call: the caller sees lost() first, and
            // a connect attempt can block (up to the client's 30 s timeout on
            // Windows when nothing listens)
            m_lost = true;
            m_wasConnected = false;
            return;
        }
        if(!tryConnect())
        {
            return;
        }
        m_status.markAllDirty();
    }

    resolveFields();
    writeDirty();

    // replies at once on a free-running design; fires onChange
    HMI::API::get().process();
}
