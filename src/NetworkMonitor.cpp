#include "NetworkMonitor.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>

#include <stdexcept>

#include <filesystem>

#include <tlhelp32.h>
#include <memory>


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
    const std::vector<TcpConnection>& connections) const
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
            connection.remotePort
        };

        snapshot.insert_or_assign(key, connection);
    }

    return snapshot;
}

ConnectionChanges NetworkMonitor::compareSnapshots(
    const ConnectionSnapshot& previous,
    const ConnectionSnapshot& current) const
{
    ConnectionChanges changes;

    for (const auto& [key, connection] : current)
    {
        auto it = previous.find(key);

        if (it == previous.end())
        {
            changes.added.push_back(connection);
        }
        else if (it->second.state != connection.state)
        {
            changes.stateChanged.push_back({
                it->second,
                connection
            });
        }
    }

    for (const auto& [key, connection] : previous)
    {
        if (!current.contains(key))
        {
            changes.removed.push_back(connection);
        }
    }

    return changes;
}