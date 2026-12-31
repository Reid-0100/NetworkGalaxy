#pragma once

#include "NetworkMonitor.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <unordered_map>

struct NetworkOverview
{
    std::size_t processCount{};
    std::size_t totalConnections{};

    // Transport protocols
    std::size_t tcpCount{};
    std::size_t udpCount{};

    // IP versions
    std::size_t ipv4Count{};
    std::size_t ipv6Count{};

    // TCP states
    std::size_t listening{};
    std::size_t connecting{};
    std::size_t established{};
    std::size_t closing{};
    std::size_t other{};
};

struct NetworkFrame
{
    std::unordered_map<std::uint32_t, ProcessInfo> processes;

    NetworkOverview overview;

    ConnectionChanges changes;

    std::chrono::steady_clock::time_point timestamp{};

    std::uint64_t frameId{};
};