#pragma once

#include <string>
#include <cstdint>

#include <vector>

struct TcpConnection
{
    std::string localAddress;
    std::string remoteAddress;

    std::uint16_t localPort{};
    std::uint16_t remotePort{};

    std::uint32_t processId{};
    std::uint32_t state{};
};


class NetworkMonitor
{
public:
    std::vector<TcpConnection> getConnections() const;
};