#include <iostream>
#include "NetworkMonitor.h"

#include <thread>
#include <chrono>
#include <utility>

#include <string_view>
#include "GalaxyRenderer.h"

int runConsoleTest()
{
    try
    {
        NetworkMonitor monitor;
        auto connections = monitor.getConnections();

        std::cout << "Total TCP entries: "
                  << connections.size() << '\n';

        auto processes = monitor.groupByProcess(connections);

        std::cout << "Total processes: "
                << processes.size() << '\n';

        std::size_t totalConnections = 0;
        std::size_t maxConnections = 0;
        std::uint32_t busiestPid = 0;

        for (const auto& [pid, process] : processes)
        {
            std::size_t count = process.connections.size();

            std::size_t listening = 0;
            std::size_t connecting = 0;
            std::size_t established = 0;
            std::size_t closing = 0;
            std::size_t other = 0;

            for (const auto& connection : process.connections)
            {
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

            std::cout << "Process: " << process.processName
                    << " | PID: " << pid
                    << " | Total: " << count
                    << " | Listening: " << listening
                    << " | Connecting: " << connecting
                    << " | Established: " << established
                    << " | Closing: " << closing
                    << " | Other: " << other
                    << '\n';

            totalConnections += count;

            if (count > maxConnections)
            {
                maxConnections = count;
                busiestPid = pid;
            }
        }

    std::cout << "\nBefore grouping: " << connections.size();
    std::cout << "\nAfter grouping: " << totalConnections;

    std::cout << "\nMost connections PID: " << busiestPid;
    std::cout << "\nConnection count: " << maxConnections << '\n';

    auto previous = monitor.createSnapshot(connections);

    // Test 1: Compare identical snapshots
    auto test = monitor.compareSnapshots(previous, previous);

    std::cout << "\n--- Static Test ---\n";

    std::cout << "Added: " << test.added.size()
            << " | Removed: " << test.removed.size()
            << " | Changed: " << test.stateChanged.size()
            << '\n';

    // Test 2: Live monitoring
    std::cout << "\n--- Live Monitoring ---\n";

    for (int i = 1; i <= 30; ++i)
    {
        std::this_thread::sleep_for(
            std::chrono::seconds(1)
        );

        auto current = monitor.createSnapshot(
            monitor.getConnections()
        );

        auto changes = monitor.compareSnapshots(
            previous,
            current
        );

        std::cout << "Sample " << i
                << " | Total: " << current.size()
                << " | Added: " << changes.added.size()
                << " | Removed: " << changes.removed.size()
                << " | Changed: " << changes.stateChanged.size()
                << std::endl;

        previous = std::move(current);
    }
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