/*!
*\file vss_client.h
*\brief The KUKSA.val v1 subscription -- a port of
*       lib/vehicle-signals/vss_client.dart (VssClient.run) and the channel
*       setup in vssClientProvider
*
* One background thread holds a VAL.Subscribe stream for the given paths and
* pushes every update it carries onto a VssQueue; the main thread does the
* rest. Flutter subscribes once and gives up when the stream fails; the
* feeder subscribes again two seconds later, so it survives a databroker
* restart.
*
* Built only with WITH_KUKSA (the Linux build, against the Yocto SDK's gRPC).
*/
#pragma once

#include "kuksa_config.h"
#include "vss_value.h"

#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

class VssClient
{
public:
    VssClient(const KuksaConfig& config, const std::vector<std::string>& signals, VssQueue& queue);
    ~VssClient();

    void start();
    void stop();

private:
    void run();

    struct Impl;
    std::unique_ptr<Impl>    m_impl;
    KuksaConfig              m_config;
    std::vector<std::string> m_signals;
    VssQueue&                m_queue;
    std::atomic<bool>        m_stop;
    std::thread              m_thread;
};
