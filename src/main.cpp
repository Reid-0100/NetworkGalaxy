#include <iostream>
#include "NetworkMonitor.h"

int main()
{
    try
    {
        NetworkMonitor monitor;
        auto connections = monitor.getConnections();

        std::cout << "Total TCP entries: "
                  << connections.size() << '\n';

        for (const auto& connection : connections)
        {
            std::cout
                << "PID: " << connection.processId
                << " | Local: " << connection.localAddress
                << ":" << connection.localPort
                << " | Remote: " << connection.remoteAddress
                << ":" << connection.remotePort
                << " | State: " << connection.state
                << '\n';
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}