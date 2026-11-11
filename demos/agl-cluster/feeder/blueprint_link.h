/*!
*\file blueprint_link.h
*\brief The feeder's side of the BluePrint client API: keep a session to
*       blueprint's --api-port and mirror VehicleStatus into the design's Data
*
* The link never calls initialize() or shutdown(): the design belongs to
* whoever runs it (blueprint --play, or VS Code), and a client that
* initializes would take over its frames. It only writes Data, which a
* running design accepts from any client, and calls process() to keep the
* session serviced.
*
* The feeder's state is authoritative. Every field it writes is watched; when
* the design changes one by itself -- a restart puts the authored values
* back, an edit reloads a module -- the watch sees a value the feeder did not
* write and the field is written again.
*/
#pragma once

#include "vehicle_status.h"

#include "db/database.h"

#include <chrono>
#include <map>
#include <string>

class BluePrintLink
{
public:
    BluePrintLink(const std::string& host, int port, VehicleStatus& status);

    /// @brief Connect if not connected (at most once a second), resolve and
    ///        watch any field not resolved yet, write every dirty field, then
    ///        process(). Call it from the main loop; never blocks for long
    void service();

    bool connected() const;

    /// @brief True once a connection that had been made was lost (blueprint
    ///        closed or restarted); stays true after a reconnect
    bool lost() const { return m_lost; }

private:
    bool tryConnect();
    void resolveFields();
    void writeDirty();

    static void onChange(const DB::Property& prop, const DB::Variant& value, void* user);

    std::string    m_host;
    int            m_port;
    VehicleStatus& m_status;
    bool           m_wasConnected;
    bool           m_warnedConnect;   // a failed connect was reported since the last success
    bool           m_warnedDenied;
    bool           m_lost;
    std::chrono::steady_clock::time_point m_nextConnect;
    std::chrono::steady_clock::time_point m_nextResolve;
    std::map<std::string, DB::Property> m_props;    // Data path -> handle
};
