#include "NetworkWorker.h"

#include <chrono>
#include <condition_variable>
#include <exception>
#include <iostream>
#include <utility>

// Destructor
NetworkWorker::~NetworkWorker()
{
    stop();
}

// Start the background thread
void NetworkWorker::start()
{
    if (workerThread.joinable())
    {
        return;
    }

    workerThread = std::jthread(
        [this](std::stop_token stopToken)
        {
            run(stopToken);
        }
    );
}

// Stop the background thread
void NetworkWorker::stop()
{
    if (workerThread.joinable())
    {
        workerThread.request_stop();
        workerThread.join();
    }
}

// Retrieve the latest published network frame
std::shared_ptr<const NetworkFrame>
NetworkWorker::getLatestFrame() const
{
    std::lock_guard<std::mutex> lock(frameMutex);

    return latestFrame;
}

// Background network monitoring loop
void NetworkWorker::run(std::stop_token stopToken)
{
    ConnectionSnapshot previousSnapshot;

    bool hasPreviousSnapshot = false;
    std::uint64_t frameId = 0;

    constexpr auto refreshInterval =
        std::chrono::seconds(1);

    std::mutex waitMutex;
    std::condition_variable_any waitCondition;

    while (!stopToken.stop_requested())
    {
        try
        {
            // Collect TCP connections
            auto connections = monitor.getConnections();

            // Create a new network frame
            auto frame = std::make_shared<NetworkFrame>();

            frame->timestamp =
                std::chrono::steady_clock::now();

            // Group connections by process
            frame->processes =
                monitor.groupByProcess(connections);

            // Calculate network statistics
            auto& overview = frame->overview;

            overview.totalConnections = connections.size();

            overview.processCount = frame->processes.size();

            if (frame->processes.contains(0))
            {
                --overview.processCount;
            }

            for (const auto& connection : connections)

            {
                // Count IP versions
                if (connection.ipVersion == IpVersion::V4)
                {
                    ++overview.ipv4Count;
                }
                else
                {
                    ++overview.ipv6Count;
                }

                // Count UDP endpoints
                if (connection.protocol == TransportProtocol::Udp)
                {
                    ++overview.udpCount;
                    continue;
                }

                // Count TCP connections
                ++overview.tcpCount;

                switch (connection.category)

                {
                    case ConnectionCategory::Listening:
                        ++overview.listening;
                        break;

                    case ConnectionCategory::Connecting:
                        ++overview.connecting;
                        break;

                    case ConnectionCategory::Established:
                        ++overview.established;
                        break;

                    case ConnectionCategory::Closing:
                        ++overview.closing;
                        break;

                    default:
                        ++overview.other;
                        break;
                }
            }

            // Create the current connection snapshot
            auto currentSnapshot =
                monitor.createSnapshot(connections);

            // Compare with the previous snapshot
            if (hasPreviousSnapshot)
            {
                frame->changes = monitor.compareSnapshots(
                    previousSnapshot,
                    currentSnapshot
                );
            }

            // Preserve the current snapshot
            previousSnapshot = std::move(currentSnapshot);

            hasPreviousSnapshot = true;

            // Assign a unique frame ID for this run
            frame->frameId = ++frameId;

            // Publish the completed frame
            {
                std::lock_guard<std::mutex> lock(frameMutex);

                latestFrame = std::move(frame);
            }
        }
        catch (const std::exception& e)
        {
            std::cerr
                << "[NetworkWorker] "
                << e.what()
                << '\n';
        }

        // Wait until the next collection or a stop request
        std::unique_lock<std::mutex> lock(waitMutex);

        waitCondition.wait_for(
            lock,
            stopToken,
            refreshInterval,
            [] { return false; }
        );
    }
}