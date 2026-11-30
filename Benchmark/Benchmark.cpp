#include <iostream>

#include "../ComponentMonitor.h"
#include "../EngineComponent.h"
#include "../LandingGearComponent.h"
#include "../HydraulicPump.h"

namespace
{
    constexpr int repeat = 5;

    void createTestComponents(ComponentMonitor& monitor, const std::size_t count)
    {
        for (std::size_t i = 0; i < count; i++)
        {
            const std::string id = "TEST-" + std::to_string(i);
            switch (i % 4)
            {
            case 0: monitor.add(std::make_unique<EngineComponent>(id, "Engine", Hours{1200.0}, 95.0, 60.0)); break;
            case 1: monitor.add(std::make_unique<EngineComponent>(id, "Engine", Hours{1850.5}, 160.0, 20.0)); break;
            case 2: monitor.add(std::make_unique<LandingGearComponent>(id, "Gear", Hours{2400.0}, 9999, 200.0)); break;
            default: monitor.add(std::make_unique<HydraulicPump>(id, "Pump", Hours{300.0}, 3000.0, std::nullopt)); break;
            }
        }
    }
}

int main()
{
    using clock = std::chrono::steady_clock;

    std::cout << "Components | allReports() average (us) | find() missing ID average (us)\n";

    for (const std::size_t count : {10u, 100u, 1000u, 10000u})
    {
        ComponentMonitor monitor;
        createTestComponents(monitor, count);

        std::size_t reportsMade = 0;
        reportsMade += monitor.allReports().size(); //untimed run for stat up slowing
        const auto reportsStart = clock::now();
        for (int run = 0; run < repeat; ++run)
        {
            reportsMade += monitor.allReports().size();
        }
        const auto reportsEnd = clock::now();


        std::size_t notFound = 0;
        if (monitor.find("MISSING") == nullptr) { ++notFound; } //untimed run for stat up slowing
        const auto findStart = clock::now();
        for (int run = 0; run < repeat; ++run)
        {
            if (monitor.find("made up") == nullptr)
            {
                ++notFound;
            }
        }
        const auto findEnd = clock::now();

        const double reportsTime = std::chrono::duration<double, std::micro>(reportsEnd - reportsStart).count() / repeat;
        const double findTime = std::chrono::duration<double, std::micro>(findEnd - findStart).count() / repeat;

        std::cout << count << ", " << reportsTime << ", " << findTime << "  (" << reportsMade << " reports, " << notFound << " searches)\n";
    }
    return 0;
}