#include "NetworkMonitor.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>

#include <stdexcept>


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