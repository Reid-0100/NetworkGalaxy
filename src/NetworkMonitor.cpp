#include "NetworkMonitor.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>

#include <stdexcept>

#include <filesystem>

#include <tlhelp32.h>
#include <memory>

#include <utility>
#include <type_traits>


static std::string convertIpAddress(DWORD ip)
{
    IN_ADDR address{};
    address.S_un.S_addr = ip;

    char buffer[INET_ADDRSTRLEN]{};

    if (inet_ntop(AF_INET, &address, buffer, sizeof(buffer)) == nullptr)
    {
        throw std::runtime_error("Failed to convert IP address");
    }

    return std::string(buffer);


}

static std::string convertIpv6Address(
    const UCHAR* ip,
    DWORD scopeId)
{
    char buffer[INET6_ADDRSTRLEN]{};

    if (inet_ntop(
            AF_INET6,
            ip,
            buffer,
            sizeof(buffer)) == nullptr)
    {
        throw std::runtime_error(
            "Failed to convert IPv6 address"
        );
    }

    std::string address(buffer);

    if (scopeId != 0)
    {
        address += "%" + std::to_string(ntohl(scopeId));
    }

    return address;
}

static ConnectionCategory classifyConnection(std::uint32_t state)
{
    switch (state)
    {
        case MIB_TCP_STATE_LISTEN:
            return ConnectionCategory::Listening;

        case MIB_TCP_STATE_SYN_SENT:
        case MIB_TCP_STATE_SYN_RCVD:
            return ConnectionCategory::Connecting;

        case MIB_TCP_STATE_ESTAB:
            return ConnectionCategory::Established;

        case MIB_TCP_STATE_FIN_WAIT1:
        case MIB_TCP_STATE_FIN_WAIT2:
        case MIB_TCP_STATE_CLOSE_WAIT:
        case MIB_TCP_STATE_CLOSING:
        case MIB_TCP_STATE_LAST_ACK:
        case MIB_TCP_STATE_TIME_WAIT:
            return ConnectionCategory::Closing;

        default:
            return ConnectionCategory::Other;
    }
}

static void collectTcp6(
    std::vector<NetworkEntry>& connections)
{
    DWORD bufferSize = 0;

    DWORD result = GetExtendedTcpTable(
        nullptr,
        &bufferSize,
        FALSE,
        AF_INET6,
        TCP_TABLE_OWNER_PID_ALL,
        0
    );

    if (result == ERROR_NOT_SUPPORTED)
    {
        return;
    }

    if (result != ERROR_INSUFFICIENT_BUFFER)
    {
        throw std::runtime_error(
            "Failed to query TCP IPv6 table size"
        );
    }

    std::vector<unsigned char> buffer(bufferSize);

    constexpr int maxAttempts = 3;

    for (int attempt = 0; attempt < maxAttempts; ++attempt)
    {
        result = GetExtendedTcpTable(
            buffer.data(),
            &bufferSize,
            FALSE,
            AF_INET6,
            TCP_TABLE_OWNER_PID_ALL,
            0
        );

        if (result != ERROR_INSUFFICIENT_BUFFER)
        {
            break;
        }

        buffer.resize(bufferSize);
    }

    if (result != NO_ERROR)
    {
        throw std::runtime_error(
            "Failed to retrieve TCP IPv6 table: "
            + std::to_string(result)
        );
    }

    const auto* tcpTable =
        reinterpret_cast<const MIB_TCP6TABLE_OWNER_PID*>(
            buffer.data()
        );

    connections.reserve(
        connections.size() + tcpTable->dwNumEntries
    );

    for (DWORD i = 0; i < tcpTable->dwNumEntries; ++i)
    {
        const auto& row = tcpTable->table[i];

        NetworkEntry connection{};

        connection.protocol = TransportProtocol::Tcp;
        connection.ipVersion = IpVersion::V6;

        connection.processId = row.dwOwningPid;
        connection.state = row.dwState;

        connection.category =
            classifyConnection(connection.state);

        connection.localAddress = convertIpv6Address(
            row.ucLocalAddr,
            row.dwLocalScopeId
        );

        connection.localPort = ntohs(
            static_cast<std::uint16_t>(row.dwLocalPort)
        );

        if (row.dwState != MIB_TCP_STATE_LISTEN)
        {
            connection.remoteAddress = convertIpv6Address(
                row.ucRemoteAddr,
                row.dwRemoteScopeId
            );

            connection.remotePort = ntohs(
                static_cast<std::uint16_t>(row.dwRemotePort)
            );
        }

        connections.push_back(std::move(connection));
    }
}

template <IpVersion Version>
static void collectUdp(
    std::vector<NetworkEntry>& connections)
{
    constexpr bool isIpv6 = Version == IpVersion::V6;

    constexpr ULONG addressFamily =
        isIpv6 ? AF_INET6 : AF_INET;

    using UdpTable = std::conditional_t<
        isIpv6,
        MIB_UDP6TABLE_OWNER_PID,
        MIB_UDPTABLE_OWNER_PID
    >;

    DWORD bufferSize = 0;

    DWORD result = GetExtendedUdpTable(
        nullptr,
        &bufferSize,
        FALSE,
        addressFamily,
        UDP_TABLE_OWNER_PID,
        0
    );

    if (result == ERROR_NOT_SUPPORTED)
    {
        return;
    }

    if (result != ERROR_INSUFFICIENT_BUFFER)
    {
        throw std::runtime_error(
            "Failed to query UDP table size: "
            + std::to_string(result)
        );
    }

    std::vector<unsigned char> buffer(bufferSize);

    constexpr int maxAttempts = 3;

    for (int attempt = 0; attempt < maxAttempts; ++attempt)
    {
        result = GetExtendedUdpTable(
            buffer.data(),
            &bufferSize,
            FALSE,
            addressFamily,
            UDP_TABLE_OWNER_PID,
            0
        );

        if (result != ERROR_INSUFFICIENT_BUFFER)
        {
            break;
        }

        buffer.resize(bufferSize);
    }

    if (result != NO_ERROR)
    {
        throw std::runtime_error(
            "Failed to retrieve UDP table: "
            + std::to_string(result)
        );
    }

    const auto* udpTable =
        reinterpret_cast<const UdpTable*>(buffer.data());

    connections.reserve(
        connections.size() + udpTable->dwNumEntries
    );

    for (DWORD i = 0; i < udpTable->dwNumEntries; ++i)
    {
        const auto& row = udpTable->table[i];

        NetworkEntry connection{};

        connection.protocol = TransportProtocol::Udp;
        connection.ipVersion = Version;
        connection.processId = row.dwOwningPid;

        connection.localPort = ntohs(
            static_cast<std::uint16_t>(row.dwLocalPort)
        );

        if constexpr (isIpv6)
        {
            connection.localAddress = convertIpv6Address(
                row.ucLocalAddr,
                row.dwLocalScopeId
            );
        }
        else
        {
            connection.localAddress =
                convertIpAddress(row.dwLocalAddr);
        }

        connections.push_back(std::move(connection));
    }
}

std::vector<TcpConnection> NetworkMonitor::getConnections() const
{
    DWORD bufferSize = 0;

    DWORD result = GetExtendedTcpTable(
        nullptr,
        &bufferSize,
        FALSE,
        AF_INET,
        TCP_TABLE_OWNER_PID_ALL,
        0
    );

    if (result != ERROR_INSUFFICIENT_BUFFER)
    {
        throw std::runtime_error("Failed to query TCP table size");
    }

    std::vector<unsigned char> buffer(bufferSize);

    result = GetExtendedTcpTable(
        buffer.data(),
        &bufferSize,
        FALSE,
        AF_INET,
        TCP_TABLE_OWNER_PID_ALL,
        0
    );

    if (result != NO_ERROR)
    {
        throw std::runtime_error("Failed to retrieve TCP table");
    }

    const auto* tcpTable =
    reinterpret_cast<const MIB_TCPTABLE_OWNER_PID*>(buffer.data());

    std::vector<TcpConnection> connections;

    connections.reserve(tcpTable->dwNumEntries);

    for (DWORD i = 0; i < tcpTable->dwNumEntries; ++i)
    {
        const auto& row = tcpTable->table[i];

        TcpConnection connection;

        connection.processId = row.dwOwningPid;
        connection.state = row.dwState;

        connection.category = classifyConnection(connection.state);

        connection.localPort = ntohs(
            static_cast<std::uint16_t>(row.dwLocalPort)
        );

        connection.remotePort = ntohs(
            static_cast<std::uint16_t>(row.dwRemotePort)
        );

        connection.localAddress = convertIpAddress(row.dwLocalAddr);

        if (row.dwState != MIB_TCP_STATE_LISTEN)
        {
            connection.remoteAddress = convertIpAddress(row.dwRemoteAddr);
        }
        else
        {
            connection.remotePort = 0;
        }

        connections.push_back(connection);
    }
    collectTcp6(connections);

    collectUdp<IpVersion::V4>(connections);
    collectUdp<IpVersion::V6>(connections);

    return connections;
}

std::unordered_map<std::uint32_t, ProcessInfo>
NetworkMonitor::groupByProcess(
    const std::vector<TcpConnection>& connections) const
 {
    std::unordered_map<std::uint32_t, ProcessInfo> processes;

    auto processNames = getProcessSnapshot();

    for (const auto& connection : connections)
    {
        auto [it, inserted] =
            processes.try_emplace(connection.processId);

        auto& process = it->second;

        if (inserted)
        {
            process.processId = connection.processId;

            auto nameIt = processNames.find(connection.processId);

            if (connection.processId == 0)
            {
                process.processName = "Unknown";
            }
            else if (nameIt != processNames.end())
            {
                process.processName = nameIt->second;
            }
            else
            {
                process.processName =
                    getProcessName(connection.processId);
            }
        }

        process.connections.push_back(connection);
    }

    return processes;
    }


std::string NetworkMonitor::getProcessName(
    std::uint32_t pid) const
{
    if (pid == 0)
    {
        return "Unknown";
    }

    HANDLE process = OpenProcess(
        PROCESS_QUERY_LIMITED_INFORMATION,
        FALSE,
        pid
    );

    if (process == nullptr)
    {
        DWORD error = GetLastError();

        return "Unknown (Error "
            + std::to_string(error) + ")";
    }

    wchar_t path[32768]{};
    DWORD size = 32768;

    BOOL success = QueryFullProcessImageNameW(
        process,
        0,
        path,
        &size
    );

    DWORD error = success ? 0 : GetLastError();

    CloseHandle(process);

    if (!success)
    {
        return "Unknown (Query Error "
            + std::to_string(error) + ")";
    }

    auto fileName = std::filesystem::path(path)
                        .filename()
                        .u8string();

    return std::string(fileName.begin(), fileName.end());
}

std::unordered_map<std::uint32_t, std::string>
NetworkMonitor::getProcessSnapshot() const
{
    std::unordered_map<std::uint32_t, std::string> processNames;

    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPPROCESS,
        0
    );

    if (snapshot == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();

        throw std::runtime_error(
            "Failed to create process snapshot: "
            + std::to_string(error)
        );
    }

    auto closeHandle = [](HANDLE handle)
    {
        CloseHandle(handle);
    };

    std::unique_ptr<void, decltype(closeHandle)>
        snapshotGuard(snapshot, closeHandle);

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (!Process32FirstW(snapshot, &entry))
    {
        DWORD error = GetLastError();

        if (error == ERROR_NO_MORE_FILES)
        {
            return processNames;
        }

        throw std::runtime_error(
            "Failed to read process snapshot: "
            + std::to_string(error)
        );
    }

    do
    {
        if (entry.th32ProcessID != 0)
        {
            auto name = std::filesystem::path(entry.szExeFile)
                            .u8string();

            processNames.emplace(
                entry.th32ProcessID,
                std::string(name.begin(), name.end())
            );
        }

    } while (Process32NextW(snapshot, &entry));

    DWORD error = GetLastError();

    if (error != ERROR_NO_MORE_FILES)
    {
        throw std::runtime_error(
            "Failed to enumerate processes: "
            + std::to_string(error)
        );
    }

    return processNames;
}

ConnectionSnapshot NetworkMonitor::createSnapshot(
    const std::vector<NetworkEntry>& connections) const
{
    ConnectionSnapshot snapshot;

    snapshot.reserve(connections.size());

    for (const auto& connection : connections)
    {
        ConnectionKey key{
            connection.processId,
            connection.localAddress,
            connection.remoteAddress,
            connection.localPort,
            connection.remotePort,
            connection.protocol,
            connection.ipVersion
        };

        auto [it, inserted] = snapshot.try_emplace(key);

        if (inserted)
        {
            it->second.entry = connection;
        }
        else
        {
            ++it->second.count;
        }
    }

    return snapshot;
}

ConnectionChanges NetworkMonitor::compareSnapshots(
    const ConnectionSnapshot& previous,
    const ConnectionSnapshot& current) const
{
    ConnectionChanges changes;

    // Detect added entries and TCP state changes
    for (const auto& [key, now] : current)
    {
        auto it = previous.find(key);

        const std::size_t before =
            it == previous.end()
            ? 0
            : it->second.count;

        if (now.count > before)
        {
            changes.added.insert(
                changes.added.end(),
                now.count - before,
                now.entry
            );
        }

        if (it != previous.end() &&
            now.entry.protocol == TransportProtocol::Tcp &&
            it->second.entry.state != now.entry.state)
        {
            changes.stateChanged.push_back({
                it->second.entry,
                now.entry
            });
        }
    }

    // Detect removed entries
    for (const auto& [key, old] : previous)
    {
        auto it = current.find(key);

        const std::size_t after =
            it == current.end()
            ? 0
            : it->second.count;

        if (old.count > after)
        {
            changes.removed.insert(
                changes.removed.end(),
                old.count - after,
                old.entry
            );
        }
    }

    return changes;
}