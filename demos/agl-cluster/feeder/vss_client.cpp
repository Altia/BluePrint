/*!
*\file vss_client.cpp
*\brief VssClient: VAL.Subscribe over gRPC, as vss_client.dart does it
*/
#include "vss_client.h"

#include "kuksa/val/v1/val.grpc.pb.h"

#include <grpcpp/grpcpp.h>

#include <chrono>
#include <cstdio>
#include <mutex>

using kuksa::val::v1::Datapoint;

namespace
{

/// @brief The scalar members of Datapoint's value oneof
VssValue toVssValue(const Datapoint& dp)
{
    switch(dp.value_case())
    {
    case Datapoint::kString: return VssValue::ofString(dp.string());
    case Datapoint::kBool:   return VssValue::ofBool(dp.bool_());
    case Datapoint::kInt32:  return VssValue::ofInt32(dp.int32());
    case Datapoint::kInt64:  return VssValue::ofInt64(dp.int64());
    case Datapoint::kUint32: return VssValue::ofUint32(dp.uint32());
    case Datapoint::kUint64: return VssValue::ofUint64(dp.uint64());
    case Datapoint::kFloat:  return VssValue::ofFloat(dp.float_());
    case Datapoint::kDouble: return VssValue::ofDouble(dp.double_());
    default:                 return VssValue();
    }
}

} // end anonymous namespace

/// @brief The live call, so stop() can cancel a blocking Read()
struct VssClient::Impl
{
    std::mutex           mutex;
    grpc::ClientContext* context = NULL;
};

VssClient::VssClient(const KuksaConfig& config, const std::vector<std::string>& signals, VssQueue& queue)
    : m_impl(new Impl), m_config(config), m_signals(signals), m_queue(queue), m_stop(false)
{
}

VssClient::~VssClient()
{
    stop();
}

void VssClient::start()
{
    m_stop = false;
    m_thread = std::thread(&VssClient::run, this);
}

void VssClient::stop()
{
    m_stop = true;
    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        if(m_impl->context != NULL)
        {
            m_impl->context->TryCancel();
        }
    }
    if(m_thread.joinable())
    {
        m_thread.join();
    }
}

void VssClient::run()
{
    const std::string target = m_config.hostname + ":" + std::to_string(m_config.port);
    (void)std::printf("feeder: Using %s\n", target.c_str());

    // TLS asked for but no CA certificate: refuse to connect. vssClientProvider
    // falls back to an insecure channel here, which would send the
    // authorization token in clear text
    if(m_config.useTls && m_config.caCertificate.empty())
    {
        (void)std::fprintf(stderr, "feeder: ERROR: use-tls is set but no CA certificate was read from %s; "
                                   "not connecting to the databroker\n",
                           m_config.caCertificateFile.c_str());
        return;
    }

    // vssClientProvider: TLS when asked for, else an insecure channel
    std::shared_ptr<grpc::ChannelCredentials> creds;
    grpc::ChannelArguments args;
    if(m_config.useTls)
    {
        (void)std::printf("feeder: Using TLS\n");
        grpc::SslCredentialsOptions ssl;
        ssl.pem_root_certs = m_config.caCertificate;
        creds = grpc::SslCredentials(ssl);
        if(!m_config.tlsServerName.empty())
        {
            args.SetSslTargetNameOverride(m_config.tlsServerName);
        }
    }
    else
    {
        creds = grpc::InsecureChannelCredentials();
    }

    // Set once a subscription has delivered data, so a later one is a resubscribe
    bool subscribedBefore = false;

    while(!m_stop)
    {
        std::shared_ptr<grpc::Channel> channel = grpc::CreateCustomChannel(target, creds, args);
        std::unique_ptr<kuksa::val::v1::VAL::Stub> stub = kuksa::val::v1::VAL::NewStub(channel);

        kuksa::val::v1::SubscribeRequest request;
        for(const std::string& path : m_signals)
        {
            kuksa::val::v1::SubscribeEntry* entry = request.add_entries();
            entry->set_path(path);
            entry->add_fields(kuksa::val::v1::FIELD_PATH);
            entry->add_fields(kuksa::val::v1::FIELD_VALUE);
        }

        grpc::ClientContext context;
        if(!m_config.authorization.empty())
        {
            context.AddMetadata("authorization", "Bearer " + m_config.authorization);
        }
        {
            std::lock_guard<std::mutex> lock(m_impl->mutex);
            m_impl->context = &context;

            // stop() sets m_stop before it takes this lock: if it ran before
            // the context was registered it found nothing to cancel, so cancel
            // here, or Read() would block until the process is killed
            if(m_stop)
            {
                context.TryCancel();
            }
        }

        std::unique_ptr<grpc::ClientReader<kuksa::val::v1::SubscribeResponse>> reader =
            stub->Subscribe(&context, request);

        kuksa::val::v1::SubscribeResponse response;
        size_t count = 0U;
        bool first = true;
        while(reader->Read(&response))
        {
            if(count == 0U)
            {
                (void)std::printf("feeder: subscribed to %zu signals\n", m_signals.size());
            }
            for(const kuksa::val::v1::EntryUpdate& update : response.updates())
            {
                if(!(update.has_entry() && !update.entry().path().empty()))
                {
                    continue;
                }
                VssValue value = toVssValue(update.entry().value());

                // The first response carries every signal's current value.
                // On a resubscribe those are state already shown, not new
                // events (the provider must not toggle on a switch again)
                value.resent = first && subscribedBefore;
                m_queue.push(update.entry().path(), value);
                ++count;
            }
            first = false;
            subscribedBefore = true;
        }
        const grpc::Status status = reader->Finish();

        {
            std::lock_guard<std::mutex> lock(m_impl->mutex);
            m_impl->context = NULL;
        }

        if(!m_stop)
        {
            (void)std::fprintf(stderr, "feeder: subscription ended (%d: %s); retrying in 2 s\n",
                               static_cast<int>(status.error_code()), status.error_message().c_str());
            for(int i = 0; (i < 20) && !m_stop; ++i)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
    }
}
