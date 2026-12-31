#include <unordered_map>
#pragma once

#include <string>
#include <cstdint>

#include <vector>
#include <functional>

#include <cstddef>

enum class ConnectionCategory
{
    Listening,
    Connecting,
    Established,
    Closing,
    Other
};

enum class TransportProtocol
{
    Tcp,
    Udp
};

enum class IpVersion
{
    V4,
    V6
};

struct NetworkEntry
{
    std::string localAddress;
    std::string remoteAddress;

    std::uint16_t localPort{};
    std::uint16_t remotePort{};

    std::uint32_t processId{};
    std::uint32_t state{};

    ConnectionCategory category{ConnectionCategory::Other};

    TransportProtocol protocol{TransportProtocol::Tcp};
    IpVersion ipVersion{IpVersion::V4};
};

using TcpConnection = NetworkEntry;

struct ConnectionKey
{
    std::uint32_t processId{};

    std::string localAddress;
    std::string remoteAddress;

    std::uint16_t localPort{};
    std::uint16_t remotePort{};

    TransportProtocol protocol{TransportProtocol::Tcp};
    IpVersion ipVersion{IpVersion::V4};

    bool operator==(const ConnectionKey& other) const = default;
};

struct ConnectionKeyHash
{
    std::size_t operator()(const ConnectionKey& key) const
    {
        std::size_t hash = 0;

        auto combine = [&hash](std::size_t value)
        {
            hash ^= value + 0x9e3779b9
                    + (hash << 6)
                    + (hash >> 2);
        };

        combine(std::hash<std::uint32_t>{}(key.processId));
        combine(std::hash<std::string>{}(key.localAddress));
        combine(std::hash<std::string>{}(key.remoteAddress));
        combine(std::hash<std::uint16_t>{}(key.localPort));
        combine(std::hash<std::uint16_t>{}(key.remotePort));

        combine(std::hash<TransportProtocol>{}(key.protocol));
        combine(std::hash<IpVersion>{}(key.ipVersion));

        return hash;
    }
};

struct ProcessInfo
{
    std::uint32_t processId{};
    std::string processName;
    std::vector<TcpConnection> connections;
};


struct SnapshotEntry
{
    NetworkEntry entry;
    std::size_t count{1};
};

using ConnectionSnapshot = std::unordered_map<
    ConnectionKey,
    SnapshotEntry,
    ConnectionKeyHash
>;

struct ConnectionStateChange
{
    TcpConnection previous;
    TcpConnection current;
};

struct ConnectionChanges
{
    std::vector<TcpConnection> added;
    std::vector<TcpConnection> removed;
    std::vector<ConnectionStateChange> stateChanged;
};

class NetworkMonitor
{
public:
    std::vector<TcpConnection> getConnections() const;

    std::unordered_map<std::uint32_t, ProcessInfo>
    groupByProcess(const std::vector<TcpConnection>& connections) const;

    ConnectionSnapshot createSnapshot(
        const std::vector<TcpConnection>& connections) const;

    ConnectionChanges compareSnapshots(
        const ConnectionSnapshot& previous,
        const ConnectionSnapshot& current) const;

private:
    std::string getProcessName(std::uint32_t pid) const;

    std::unordered_map<std::uint32_t, std::string>
    getProcessSnapshot() const;
};