/*!
*\file main.cpp
*\brief agl-cluster-feeder: drive the agl-cluster design from the
*       same data the AGL Flutter cluster dashboard reads
*
* Usage:
*   agl-cluster-feeder [--host HOST] [--port PORT] [--source kuksa|sim] [--verbose]
*                          [--exit-with-blueprint]
*
*   --host, --port  blueprint's API endpoint (--api-port). Default
*                   ALTIA_BLUEPRINT_HOST / ALTIA_BLUEPRINT_PORT, else
*                   127.0.0.1:7569
*   --source kuksa  subscribe to the KUKSA.val databroker as the Flutter
*                   dashboard does, with its configuration and token
*                   (the default where built with WITH_KUKSA: the AGL build)
*   --source sim    play a simulated drive cycle instead
*                   (the only source on Windows)
*   --verbose       print every signal update as it arrives
*   --exit-with-blueprint
*                   exit when blueprint goes away after a connection was
*                   made (closing --play's window), instead of reconnecting
*
* The pieces follow lib/vehicle-signals/ of the Flutter app:
*   kuksa_config  config.dart        where the databroker is, TLS, the token
*   vss_client    vss_client.dart    the VAL.Subscribe stream
*   vss_provider  vss_provider.dart  each signal into VehicleStatus
*   vehicle_status vehicle_status_provider.dart, plus the clock of provider.dart
* and blueprint_link mirrors VehicleStatus into the design's Data, the part
* Riverpod's ref.watch does for the Flutter widgets.
*
* Threads: a source thread fills a VssQueue; the main thread drains it, runs
* the provider and owns every client API call.
*/
#include "blueprint_link.h"
#include "drive_simulator.h"
#include "vehicle_status.h"
#include "vss_provider.h"
#include "vss_value.h"
#if defined(WITH_KUKSA)
#include "kuksa_config.h"
#include "vss_client.h"
#endif

#include "hmi/client.h"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>

namespace
{

std::atomic<bool> g_stop(false);

void onSignal(int)
{
    g_stop = true;
}

/// @brief A TCP port: digits only, 1 to 65535. Leaves port alone and returns
///        false for anything else
bool parsePort(const char* text, int& port)
{
    char* end = NULL;
    const long v = std::strtol(text, &end, 10);
    if((end == text) || (*end != '\0') || (v < 1L) || (v > 65535L))
    {
        return false;
    }
    port = static_cast<int>(v);
    return true;
}

int usage(const char* argv0)
{
    (void)std::fprintf(stderr, "usage: %s [--host HOST] [--port PORT] [--source kuksa|sim] [--verbose] [--exit-with-blueprint]\n", argv0);
    return 2;
}

/// @brief One update for --verbose, with its Datapoint type
void printUpdate(const VssUpdate& u)
{
    const char* path = u.first.c_str();
    const VssValue& v = u.second;

    switch(v.kind)
    {
    case VssValue::Kind::String: (void)std::printf("vss: %s = \"%s\" (string)\n", path, v.s.c_str()); break;
    case VssValue::Kind::Bool:   (void)std::printf("vss: %s = %s (bool)\n", path, v.b ? "true" : "false"); break;
    case VssValue::Kind::Int32:  (void)std::printf("vss: %s = %lld (int32)\n", path, static_cast<long long>(v.i)); break;
    case VssValue::Kind::Int64:  (void)std::printf("vss: %s = %lld (int64)\n", path, static_cast<long long>(v.i)); break;
    case VssValue::Kind::Uint32: (void)std::printf("vss: %s = %llu (uint32)\n", path, static_cast<unsigned long long>(v.u)); break;
    case VssValue::Kind::Uint64: (void)std::printf("vss: %s = %llu (uint64)\n", path, static_cast<unsigned long long>(v.u)); break;
    case VssValue::Kind::Float:  (void)std::printf("vss: %s = %g (float)\n", path, v.d); break;
    case VssValue::Kind::Double: (void)std::printf("vss: %s = %g (double)\n", path, v.d); break;
    default:                     (void)std::printf("vss: %s = (no value)\n", path); break;
    }
}

} // end anonymous namespace

int main(int argc, char** argv)
{
    // line by line even into a log file or a pipe (a service's journal).
    // The Microsoft CRT has no line buffering (_IOLBF is full buffering) and
    // rejects a zero size with a buffered mode as an invalid parameter, which
    // aborts the process: unbuffered there
#if defined(_WIN32)
    (void)std::setvbuf(stdout, NULL, _IONBF, 0);
#else
    (void)std::setvbuf(stdout, NULL, _IOLBF, 0);
#endif

    std::string host = HMI::Client::DefaultHost;
    int port = HMI::Client::DefaultPort;
#if defined(WITH_KUKSA)
    std::string source = "kuksa";
#else
    std::string source = "sim";
#endif
    bool verbose = false;
    bool exitWithBlueprint = false;

    if(const char* env = std::getenv(HMI::Client::HostEnv))
    {
        host = env;
    }
    if(const char* env = std::getenv(HMI::Client::PortEnv))
    {
        if(!parsePort(env, port))
        {
            (void)std::fprintf(stderr, "feeder: ignoring %s=\"%s\": not a port number (1-65535)\n",
                               HMI::Client::PortEnv, env);
        }
    }

    for(int a = 1; a < argc; ++a)
    {
        const bool hasValue = (a + 1) < argc;
        if((std::strcmp(argv[a], "--host") == 0) && hasValue)
        {
            host = argv[++a];
        }
        else if((std::strcmp(argv[a], "--port") == 0) && hasValue)
        {
            if(!parsePort(argv[++a], port))
            {
                (void)std::fprintf(stderr, "feeder: --port \"%s\": not a port number (1-65535)\n", argv[a]);
                return 2;
            }
        }
        else if((std::strcmp(argv[a], "--source") == 0) && hasValue)
        {
            source = argv[++a];
        }
        else if(std::strcmp(argv[a], "--verbose") == 0)
        {
            verbose = true;
        }
        else if(std::strcmp(argv[a], "--exit-with-blueprint") == 0)
        {
            exitWithBlueprint = true;
        }
        else
        {
            return usage(argv[0]);
        }
    }

#if !defined(WITH_KUKSA)
    if(source == "kuksa")
    {
        (void)std::fprintf(stderr, "feeder: this build has no KUKSA client (WITH_KUKSA); use --source sim\n");
        return 2;
    }
#endif
    if((source != "kuksa") && (source != "sim"))
    {
        return usage(argv[0]);
    }

    (void)std::signal(SIGINT, &onSignal);
    (void)std::signal(SIGTERM, &onSignal);

    VehicleStatus status;
    VssProvider provider(status);
    VssQueue queue;
    BluePrintLink link(host, port, status);

    std::unique_ptr<DriveSimulator> sim;
#if defined(WITH_KUKSA)
    std::unique_ptr<VssClient> kuksa;
    if(source == "kuksa")
    {
        kuksa.reset(new VssClient(KuksaConfig::load(), VssProvider::signals(), queue));
        kuksa->start();
    }
#endif
    if(source == "sim")
    {
        sim.reset(new DriveSimulator(queue));
        sim->start();
    }

    (void)std::printf("feeder: writing to blueprint at %s:%d (Ctrl+C to stop)\n", host.c_str(), port);

    // clockProvider: Timer.periodic(5 s, DateTime.now())
    std::chrono::steady_clock::time_point nextClock = std::chrono::steady_clock::now();

    while(!g_stop)
    {
        for(const VssUpdate& u : queue.drain())
        {
            if(verbose)
            {
                printUpdate(u);
            }
            provider.handleSignalUpdate(u.first, u.second);
        }

        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        if(now >= nextClock)
        {
            status.updateClock();
            nextClock = now + std::chrono::seconds(5);
        }

        link.service();
        if(exitWithBlueprint && link.lost())
        {
            (void)std::printf("feeder: blueprint closed\n");
            break;
        }

        // half a 60 Hz frame: CAN arrives at 20 Hz, so no update waits long
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }

    (void)std::printf("feeder: stopping\n");
    if(sim)
    {
        sim->stop();
    }
#if defined(WITH_KUKSA)
    if(kuksa)
    {
        kuksa->stop();
    }
#endif
    HMI::Client::disconnect();
    return 0;
}
