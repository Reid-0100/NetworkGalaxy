#include <iostream>
#include "NetworkMonitor.h"

#include <thread>
#include <chrono>
#include <utility>

#include <string_view>
#include "GalaxyRenderer.h"
#include <exception>

int runConsoleTest()
{
    try
    {
        NetworkMonitor monitor;

        auto connections = monitor.getConnections();
        auto processes = monitor.groupByProcess(connections);

        std::size_t processCount = processes.size();

        if (processes.contains(0))
        {
            --processCount;
        }

        std::size_t totalEntries = 0;

        std::size_t tcpCount = 0;
        std::size_t udpCount = 0;
        std::size_t ipv4Count = 0;
        std::size_t ipv6Count = 0;

        std::size_t maxConnections = 0;
        std::uint32_t busiestPid = 0;

        std::cout << "--- Process Statistics ---\n";

        for (const auto& [pid, process] : processes)
        {
            const auto count = process.connections.size();

            std::size_t tcp = 0;
            std::size_t udp = 0;
            std::size_t ipv4 = 0;
            std::size_t ipv6 = 0;

            std::size_t listening = 0;
            std::size_t connecting = 0;
            std::size_t established = 0;
            std::size_t closing = 0;
            std::size_t other = 0;

            for (const auto& connection : process.connections)
            {
                if (connection.ipVersion == IpVersion::V4)
                {
                    ++ipv4;
                }
                else
                {
                    ++ipv6;
                }

                if (connection.protocol == TransportProtocol::Udp)
                {
                    ++udp;
                    continue;
                }

                ++tcp;

                switch (connection.category)
                {
                    case ConnectionCategory::Listening:
                        ++listening;
                        break;

                    case ConnectionCategory::Connecting:
                        ++connecting;
                        break;

                    case ConnectionCategory::Established:
                        ++established;
                        break;

                    case ConnectionCategory::Closing:
                        ++closing;
                        break;

                    default:
                        ++other;
                        break;
                }
            }

            if (tcp + udp != count ||
                ipv4 + ipv6 != count ||
                listening + connecting + established
                + closing + other != tcp)
            {
                std::cerr << "[FAIL] Invalid statistics for PID "
                          << pid << '\n';

                return 1;
            }

            std::cout
                << "Process: " << process.processName
                << " | PID: " << pid
                << " | Total: " << count
                << " | TCP: " << tcp
                << " | UDP: " << udp
                << " | IPv4: " << ipv4
                << " | IPv6: " << ipv6
                << " | Listening: " << listening
                << " | Connecting: " << connecting
                << " | Established: " << established
                << " | Closing: " << closing
                << " | Other: " << other
                << '\n';

            totalEntries += count;

            tcpCount += tcp;
            udpCount += udp;
            ipv4Count += ipv4;
            ipv6Count += ipv6;

            if (pid != 0 && count > maxConnections)
            {
                maxConnections = count;
                busiestPid = pid;
            }
        }

        std::cout << "\n--- Network Overview ---\n";

        std::cout << "Total processes: "
                  << processCount << '\n';

        std::cout << "Total network entries: "
                  << connections.size() << '\n';

        std::cout << "TCP: " << tcpCount << '\n';
        std::cout << "UDP: " << udpCount << '\n';
        std::cout << "IPv4: " << ipv4Count << '\n';
        std::cout << "IPv6: " << ipv6Count << '\n';

        std::cout << "Most entries PID: "
                  << busiestPid << '\n';

        std::cout << "Entry count: "
                  << maxConnections << '\n';

        // Test 1: Grouping consistency
        if (totalEntries != connections.size())
        {
            std::cerr << "[FAIL] Process grouping\n";
            return 1;
        }

        std::cout << "[PASS] Process grouping\n";

        // Test 2: Protocol statistics
        if (tcpCount + udpCount != totalEntries ||
            ipv4Count + ipv6Count != totalEntries)
        {
            std::cerr << "[FAIL] Protocol statistics\n";
            return 1;
        }

        std::cout << "[PASS] Protocol statistics\n";

        // Test 3: Identical snapshots
        auto previous = monitor.createSnapshot(connections);

        std::size_t snapshotTcp = 0;
        std::size_t snapshotUdp = 0;

        for (const auto& [key, record] : previous)
        {
            if (record.entry.protocol == TransportProtocol::Tcp)
            {
                snapshotTcp += record.count;
            }
            else
            {
                snapshotUdp += record.count;
            }
        }

        std::size_t previousTotal =
            snapshotTcp + snapshotUdp;

        std::cout << "\n--- Snapshot Diagnostics ---\n";

        std::cout << "Raw entries: "
                << connections.size() << '\n';

        std::cout << "Unique keys: "
                << previous.size() << '\n';

        std::cout << "Snapshot entries: "
                << previousTotal << '\n';

        std::cout << "Raw TCP: "
                << tcpCount << '\n';

        std::cout << "Snapshot TCP: "
                << snapshotTcp << '\n';

        std::cout << "Raw UDP: "
                << udpCount << '\n';

        std::cout << "Snapshot UDP: "
                << snapshotUdp << '\n';

        if (snapshotTcp != tcpCount ||
            snapshotUdp != udpCount ||
            previousTotal != connections.size())
        {
            std::cerr << "[FAIL] Snapshot data integrity\n";
            return 1;
        }

        std::cout << "[PASS] Snapshot data integrity\n";

        auto test = monitor.compareSnapshots(
            previous,
            previous
        );

        if (!test.added.empty() ||
            !test.removed.empty() ||
            !test.stateChanged.empty())
        {
            std::cerr << "[FAIL] Static snapshot comparison\n";
            return 1;
        }

        std::cout << "[PASS] Static snapshot comparison\n";

        // Test 4: Live monitoring
        std::cout << "\n--- Live Monitoring ---\n";

        constexpr int sampleCount = 5;
        constexpr auto sampleInterval =
            std::chrono::seconds(1);

        for (int i = 1; i <= sampleCount; ++i)
        {
            std::this_thread::sleep_for(sampleInterval);

            auto currentConnections = monitor.getConnections();

            auto current = monitor.createSnapshot(
                currentConnections
            );

            auto changes = monitor.compareSnapshots(
                previous,
                current
            );

            std::size_t currentTotal = 0;

            for (const auto& [key, record] : current)
            {
                currentTotal += record.count;
            }

            if (currentTotal != currentConnections.size())
            {
                std::cerr << "[FAIL] Snapshot data integrity\n";
                return 1;
            }

            if (previousTotal + changes.added.size()
                != currentTotal + changes.removed.size())
            {
                std::cerr << "[FAIL] Snapshot consistency\n";
                return 1;
            }

            std::cout
                << "Sample " << i
                << " | Total: " << currentTotal
                << " | Added: " << changes.added.size()
                << " | Removed: " << changes.removed.size()
                << " | Changed: " << changes.stateChanged.size()
                << '\n';

            previousTotal = currentTotal;
            previous = std::move(current);
        }

        std::cout << "[PASS] Live monitoring consistency\n";

        std::cout << "\nAll tests passed.\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}

int main(int argc, char* argv[])
{
    if (argc > 1 && std::string_view(argv[1]) == "--test")
    {
        return runConsoleTest();
    }

    GalaxyRenderer renderer;
    renderer.run();

    return 0;
}