#pragma once

#include "NetworkFrame.h"
#include "NetworkMonitor.h"

#include <thread>
#include <mutex>
#include <memory>
#include <stop_token>

class NetworkWorker
{
public:
    NetworkWorker() = default;
    ~NetworkWorker();

    NetworkWorker(const NetworkWorker&) = delete;
    NetworkWorker& operator=(const NetworkWorker&) = delete;

    void start();
    void stop();

    std::shared_ptr<const NetworkFrame> getLatestFrame() const;

private:
    NetworkMonitor monitor;

    mutable std::mutex frameMutex;

    std::shared_ptr<const NetworkFrame> latestFrame;

    void run(std::stop_token stopToken);

    std::jthread workerThread;
};