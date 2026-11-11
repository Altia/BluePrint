/*!
*\file vss_provider.h
*\brief The cluster's signal handling -- a port of
*       lib/vehicle-signals/vss_provider.dart (DashboardVssClient)
*/
#pragma once

#include "vehicle_status.h"
#include "vss_value.h"

#include <string>
#include <vector>

class VssProvider
{
public:
    explicit VssProvider(VehicleStatus& status) : m_status(status) {}

    /// @brief DashboardVssClient.signals: the paths to subscribe to
    static std::vector<std::string> signals();

    /// @brief DashboardVssClient.handleSignalUpdates: one update into the state
    void handleSignalUpdate(const std::string& path, const VssValue& value);

private:
    /// @brief numToGear: 126 P, 127 D, 0 N, -1 R, anything else null
    static const char* numToGear(int64_t number);

    VehicleStatus& m_status;
};
