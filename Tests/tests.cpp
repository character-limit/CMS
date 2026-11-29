#include <gtest/gtest.h>

#include "CommandLineInterface.h"
#include "ComponentMonitor.h"
#include "EngineComponent.h"
#include "HydraulicPump.h"
#include "LandingGearComponent.h"
#include "Parser.h"
#include "Status.h"
namespace
{
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

    void loadExample(ComponentMonitor& monitor)
    {
        monitor.add(std::make_unique<EngineComponent>("EN-1", "Left Engine", Hours{1200.0}, 95.0, 60.0));
        monitor.add(std::make_unique<EngineComponent>("EN-2", "Right Engine", Hours{1850.5}, 160.0, 20.0));
        monitor.add(std::make_unique<LandingGearComponent>("LG-1", "Main Landing Gear", Hours{2400.0}, 9999, 200.0));
        monitor.add(std::make_unique<HydraulicPump>("HY-1", "Hydraulic Pump", Hours{300.0}, 3000.0, std::nullopt));
    }

    std::string lower(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return text;
    }

    bool contains(const std::string& text, const std::string& part)
    {
        return lower(text).find(lower(part)) != std::string::npos;
    }

    std::string runMenu(const std::string& typed)
    {
        ComponentMonitor monitor;
        loadExample(monitor);
        std::istringstream input(typed);
        std::ostringstream output;
        CommandLineInterface menu(monitor, input, output);
        menu.run();
        return output.str();
    }

    std::string after(const std::string& text, const std::string& marker)
    {
        const std::size_t position = lower(text).rfind(lower(marker));
        return position == std::string::npos ? "" : text.substr(position);
    }
}
TEST(Status, TS1)
{
    StatusReport report;
    EXPECT_EQ(report.getStatus(), Status::Normal);

    report.raise(Status::Unknown, "first");
    report.raise(Status::MaintenanceRequired, "second");
    report.raise(Status::Unknown, "third");
    EXPECT_EQ(report.getStatus(), Status::MaintenanceRequired);
}

TEST(Status, TS2)
{
    StatusReport normal;
    StatusReport unknown;
    unknown.raise(Status::Unknown, "missing");

    StatusReport report;
    report.raise(Status::Unknown, "first");
    report.raise(Status::MaintenanceRequired, "second");
    report.raise(Status::Unknown, "third");

    ASSERT_EQ(report.getMessages().size(), 3u);
    EXPECT_EQ(report.getMessages()[0], "first");
    EXPECT_EQ(report.getMessages()[1], "second");
    EXPECT_EQ(report.getMessages()[2], "third");

    EXPECT_FALSE(normal.requiresAttention());
    EXPECT_TRUE(unknown.requiresAttention());
    EXPECT_TRUE(report.requiresAttention());
}

TEST(Component, TC1)
{
    EngineComponent engine("EN", "Test", Hours{50.0}, std::nullopt, std::nullopt);
    EXPECT_EQ(engine.getId(), "EN");
    EXPECT_EQ(engine.getName(), "Test");
    EXPECT_EQ(engine.getHoursSinceService().count(), 50.0);

    EXPECT_NO_THROW(EngineComponent("EN2", "TestZero", Hours{0.0}, std::nullopt, std::nullopt));
    EngineComponent engine2("EN2", "TestZero", Hours{0.0}, std::nullopt, std::nullopt);
    EXPECT_EQ(engine2.getId(), "EN2");
    EXPECT_EQ(engine2.getName(), "TestZero");
    EXPECT_EQ(engine2.getHoursSinceService().count(), 0.0);
}

TEST(Component, TC2)
{
    EXPECT_ANY_THROW(EngineComponent("", "Test", Hours{1.0}, std::nullopt, std::nullopt));
    EXPECT_ANY_THROW(EngineComponent("EN-T", "", Hours{1.0}, std::nullopt, std::nullopt));
    EXPECT_ANY_THROW(EngineComponent("EN-T", "Test", Hours{-1.0}, std::nullopt, std::nullopt));
    EXPECT_ANY_THROW(EngineComponent("EN-T", "Test", Hours{kNaN}, std::nullopt, std::nullopt));
}

TEST(Component, TC3)
{
    EngineComponent engine("EN-T", "RenameTest", Hours{0.0}, std::nullopt, std::nullopt);
    EXPECT_EQ(engine.getName(), "RenameTest");
    engine.setName("Test");
    EXPECT_EQ(engine.getName(), "Test");

    EXPECT_ANY_THROW(engine.setName(""));
    EXPECT_EQ(engine.getName(), "Test");
}

TEST(Component, TC4)
{
    EngineComponent engine("EN-T", "Test", Hours{50.0}, std::nullopt, std::nullopt);
    engine.logHours(Hours{5.0});
    EXPECT_EQ(engine.getHoursSinceService().count(), 55.0);

    EXPECT_ANY_THROW(engine.logHours(Hours{0.0}));
    EXPECT_ANY_THROW(engine.logHours(Hours{-5.0}));
    EXPECT_ANY_THROW(engine.logHours(Hours{kNaN}));
    EXPECT_EQ(engine.getHoursSinceService().count(), 55.0);
}

TEST(Component, TC5)
{
    EngineComponent engine("EN-T", "Test", Hours{50.0}, std::nullopt, std::nullopt);
    EXPECT_EQ(engine.getHoursSinceService().count(), 50.0);
    engine.recordService();
    EXPECT_EQ(engine.getHoursSinceService().count(), 0.0);
}

TEST(Component, TC6)
{
    EXPECT_EQ(EngineComponent("EN-A", "A", Hours{1999.9}, 95.0, 60.0).assessStatus().getStatus(), Status::Normal);
    EXPECT_EQ(EngineComponent("EN-B", "B", Hours{2000.0}, 95.0, 60.0).assessStatus().getStatus(), Status::MaintenanceRequired);
    EXPECT_EQ(EngineComponent("EN-C", "C", Hours{2000.1}, 95.0, 60.0).assessStatus().getStatus(), Status::MaintenanceRequired);
}

TEST(Engine, TE1)
{
    EXPECT_EQ(EngineComponent("EN-A", "A", Hours{0.0}, 95.0, 60.0).assessStatus().getStatus(), Status::Normal);
    EngineComponent test("EN-A", "A", Hours{0.0}, 95.0, 60.0);

    test.setOilPressure(25.0);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::Normal);
    test.setOilPressure(100.0);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::Normal);
    test.setOilPressure(24.9);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::MaintenanceRequired);
    test.setOilPressure(100.1);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::MaintenanceRequired);

}

TEST(Engine, TE2)
{
    EXPECT_EQ(EngineComponent("EN-A", "A", Hours{0.0}, 95.0, 60.0).assessStatus().getStatus(), Status::Normal);
    EngineComponent test("EN-A", "A", Hours{0.0}, 95.0, 60.0);

    test.setOilTemp(150.0);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::Normal);
    test.setOilTemp(150.1);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::MaintenanceRequired);
}

TEST(Engine, TE3)
{
    EXPECT_NO_THROW(EngineComponent("EN-A", "A", Hours{0.0}, -20.0, 0.0));
    EXPECT_NO_THROW(EngineComponent("EN-B", "B", Hours{0.0}, 300.0, 160.0));
    EXPECT_ANY_THROW(EngineComponent("EN-C", "C", Hours{0.0}, -20.1, std::nullopt));
    EXPECT_ANY_THROW(EngineComponent("EN-D", "D", Hours{0.0}, 300.1, std::nullopt));
    EXPECT_ANY_THROW(EngineComponent("EN-E", "E", Hours{0.0}, std::nullopt, -0.1));
    EXPECT_ANY_THROW(EngineComponent("EN-F", "F", Hours{0.0}, std::nullopt, 160.1));
    EXPECT_ANY_THROW(EngineComponent("EN-G", "G", Hours{0.0}, kNaN, std::nullopt));
}

TEST(Engine, TE4)
{
    const StatusReport none = EngineComponent("EN-A", "A", Hours{0.0}, std::nullopt, std::nullopt).assessStatus();
    EXPECT_EQ(none.getStatus(), Status::Unknown);
    EXPECT_EQ(none.getMessages().size(), 2u);
    const StatusReport mixed = EngineComponent("EN-B", "B", Hours{0.0}, std::nullopt, 20.0).assessStatus();
    EXPECT_EQ(mixed.getStatus(), Status::MaintenanceRequired);
    EXPECT_EQ(mixed.getMessages().size(), 2u);
}

TEST(Engine, TE5)
{
    EngineComponent engine("EN-A", "A", Hours{0.0}, 95.0, 60.0);
    EXPECT_ANY_THROW(engine.setOilTemp(999.0));
    EXPECT_EQ(engine.getOilTemp(), 95.0);
}

TEST(LandingGear, TL1)
{
    EXPECT_NO_THROW(LandingGearComponent("LG-A", "A", Hours{0.0}, 0, 200.0));
    EXPECT_ANY_THROW(LandingGearComponent("LG-B", "B", Hours{0.0}, -1, 200.0));
}

TEST(LandingGear, TL2)
{
    LandingGearComponent gear("LG-A", "A", Hours{0.0}, 9999, 200.0);
    EXPECT_EQ(gear.assessStatus().getStatus(), Status::Normal);

    gear.recordCycle();
    EXPECT_EQ(gear.getCyclesSinceService(), 10000);
    EXPECT_EQ(gear.assessStatus().getStatus(), Status::MaintenanceRequired);
}

TEST(LandingGear, TL3)
{
    LandingGearComponent test("LG-A", "A", Hours{0.0}, 0, 200.0);
    test.setTyrePressure(180.0);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::Normal);
    test.setTyrePressure(179.9);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::MaintenanceRequired);
    EXPECT_NO_THROW(test.setTyrePressure(0.0));
    EXPECT_NO_THROW(test.setTyrePressure(250.0));
    EXPECT_ANY_THROW(test.setTyrePressure(-0.1));
    EXPECT_ANY_THROW(test.setTyrePressure(250.1));
    EXPECT_EQ(test.getTyrePressure(), 250.0);
}

TEST(LandingGear, TL4)
{
    LandingGearComponent gear("LG-A", "A", Hours{2999.0}, 10000, 200.0);
    EXPECT_EQ(gear.assessStatus().getStatus(), Status::MaintenanceRequired);
    gear.recordService();
    EXPECT_EQ(gear.getHoursSinceService().count(), 0.0);
    EXPECT_EQ(gear.getCyclesSinceService(), 0);
    EXPECT_EQ(gear.assessStatus().getStatus(), Status::Normal);
}

TEST(LandingGear, TL5)
{
    EXPECT_EQ(LandingGearComponent("LG-A", "A", Hours{3000.0}, 0, 200.0).assessStatus().getStatus(), Status::MaintenanceRequired);
    EXPECT_EQ(LandingGearComponent("LG-B", "B", Hours{0.0}, 0, std::nullopt).assessStatus().getStatus(), Status::Unknown);
}

TEST(Pump, TP1)
{
    HydraulicPump test("HY-A", "A", Hours{0.0}, 3000.0, 50.0);

    test.setPressure(2500.0);
    test.setFluidTemp(100.0);
    EXPECT_EQ(test.assessStatus().getStatus(), Status::Normal);

    test.setPressure(2499.9);
    test.setFluidTemp(100.1);
    const StatusReport over = test.assessStatus();
    EXPECT_EQ(over.getStatus(), Status::MaintenanceRequired);
    EXPECT_EQ(over.getMessages().size(), 2u);
}

TEST(Pump, TP2)
{
    EXPECT_NO_THROW(HydraulicPump("HY-A", "A", Hours{0.0}, 0.0, -50.0));
    EXPECT_NO_THROW(HydraulicPump("HY-B", "B", Hours{0.0}, 4000.0, 150.0));
    EXPECT_ANY_THROW(HydraulicPump("HY-C", "C", Hours{0.0}, -0.1, std::nullopt));
    EXPECT_ANY_THROW(HydraulicPump("HY-D", "D", Hours{0.0}, 4000.1, std::nullopt));
    EXPECT_ANY_THROW(HydraulicPump("HY-E", "E", Hours{0.0}, std::nullopt, -50.1));
    EXPECT_ANY_THROW(HydraulicPump("HY-F", "F", Hours{0.0}, std::nullopt, 150.1));
}

TEST(Pump, TP3)
{
    EXPECT_EQ(HydraulicPump("HY-A", "A", Hours{2000.0}, 3000.0, 50.0).assessStatus().getStatus(), Status::MaintenanceRequired);
    EXPECT_EQ(HydraulicPump("HY-B", "B", Hours{0.0}, 3000.0, std::nullopt).assessStatus().getStatus(), Status::Unknown);
}

TEST(Monitor, TM1)
{
    ComponentMonitor monitor;
    loadExample(monitor);
    EXPECT_ANY_THROW(monitor.add(std::make_unique<EngineComponent>("EN-1", "Duplicate", Hours{0.0}, std::nullopt, std::nullopt)));
    monitor.remove("EN-1");
    EXPECT_NO_THROW(monitor.add(std::make_unique<EngineComponent>("EN-1", "Replacement", Hours{0.0}, std::nullopt, std::nullopt)));
}

TEST(Monitor, TM2)
{
    ComponentMonitor monitor;
    loadExample(monitor);
    EXPECT_EQ(monitor.find("smongewongie45"), nullptr);
    EXPECT_NE(monitor.find("LG-1"), nullptr);
}

TEST(Monitor, TM3)
{
    ComponentMonitor monitor;
    loadExample(monitor);
    EXPECT_TRUE(monitor.remove("LG-1"));
    EXPECT_FALSE(monitor.remove("LG-1"));
    EXPECT_FALSE(monitor.remove("smongewongie45"));
}

TEST(Monitor, TM4)
{
    ComponentMonitor monitor;
    loadExample(monitor);
    const auto reports = monitor.allReports();
    ASSERT_EQ(reports.size(), 4u);
    EXPECT_EQ(reports[0].report.getStatus(), Status::Normal);
    EXPECT_EQ(reports[1].report.getStatus(), Status::MaintenanceRequired);
    EXPECT_EQ(reports[2].report.getStatus(), Status::Normal);
    EXPECT_EQ(reports[3].report.getStatus(), Status::Unknown);
}

TEST(Polymorphism, T1)
{
    const EngineComponent engine("EN-A", "A", Hours{2500.0}, 95.0, 60.0);
    const LandingGearComponent gear("LG-A", "A", Hours{2500.0}, 0, 200.0);
    const HydraulicPump pump("HY-A", "A", Hours{2500.0}, 3000.0, 50.0);
    const Component& e = engine;
    const Component& g = gear;
    const Component& p = pump;
    EXPECT_EQ(e.assessStatus().getStatus(), Status::MaintenanceRequired);
    EXPECT_EQ(g.assessStatus().getStatus(), Status::Normal);
    EXPECT_EQ(p.assessStatus().getStatus(), Status::MaintenanceRequired);
    EXPECT_TRUE(contains(e.description(), "Oil"));
    EXPECT_TRUE(contains(g.description(), "Cycles"));
    EXPECT_TRUE(contains(p.description(), "Fluid"));
}

TEST(Polymorphism, T2)
{
    LandingGearComponent gear("LG-A", "A", Hours{500.0}, 400, 200.0);
    Component& base = gear;
    base.recordService();
    EXPECT_EQ(gear.getHoursSinceService().count(), 0.0);
    EXPECT_EQ(gear.getCyclesSinceService(), 0);
}

TEST(Parser, TI1)
{
    EXPECT_EQ(parseFiniteNumber("40"), 40.0);
    EXPECT_EQ(parseFiniteNumber(" -1.1 "), -1.1);
    EXPECT_EQ(parseFiniteNumber("+7"), 7.0);
    EXPECT_EQ(parseFiniteNumber("0.5"), 0.5);
    EXPECT_EQ(parseFiniteNumber(".5"), 0.5);
    EXPECT_EQ(parseFiniteNumber("1."), 1.0);
}

TEST(Parser, TI2)
{
    EXPECT_FALSE(parseFiniteNumber("").has_value());
    EXPECT_FALSE(parseFiniteNumber("abc").has_value());
    EXPECT_FALSE(parseFiniteNumber("123abc").has_value());
    EXPECT_FALSE(parseFiniteNumber("1 2").has_value());
    EXPECT_FALSE(parseFiniteNumber("?").has_value());
    EXPECT_FALSE(parseFiniteNumber("+").has_value());
    EXPECT_FALSE(parseFiniteNumber(".").has_value());
    EXPECT_FALSE(parseFiniteNumber("1.2.3").has_value());
    EXPECT_FALSE(parseFiniteNumber("£10").has_value());
}

TEST(Parser, TI3)
{
    EXPECT_FALSE(parseFiniteNumber("nan").has_value());
    EXPECT_FALSE(parseFiniteNumber("inf").has_value());
    EXPECT_FALSE(parseFiniteNumber("1e2").has_value());
    EXPECT_FALSE(parseFiniteNumber("10000012145451654165325641564156156165135145616516515212314523614325132143521623412561324512361453212345132145325123145321345162314532123415236145321623451326145321632451326145000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000").has_value());
}

TEST(Parser, TI4)
{
    EXPECT_EQ(parseWholeNumber("10"), 10);
    EXPECT_EQ(parseWholeNumber("-5"), -5);
    EXPECT_EQ(parseWholeNumber("0"), 0);
    EXPECT_FALSE(parseWholeNumber("0.5").has_value());
    EXPECT_FALSE(parseWholeNumber("one").has_value());
    EXPECT_FALSE(parseWholeNumber("").has_value());
}

TEST(Menu, TU1)
{
    for (const std::string choice : {"abc", "10", "-1", "0.5", ""})
    {
        const std::string output = runMenu(choice + "\n0\n");
        EXPECT_TRUE(contains(output, "Invalid choice")) << "choice: \"" << choice << "\"";
        EXPECT_NE(lower(output).find("1 - add component"), lower(output).rfind("1 - add component"))
            << "menu not shown again after: \"" << choice << "\"";
    }
}

TEST(Menu, TU2)
{
    const std::string found = runMenu("7\nEN-2\n0\n");
    EXPECT_TRUE(contains(found, "EN-2 | Engine | Right Engine"));
    EXPECT_TRUE(contains(found, "Status:"));
    EXPECT_TRUE(contains(found, "    - "));

    EXPECT_TRUE(contains(runMenu("7\negg\n0\n"), "No Component Found For ID: egg"));
}

TEST(Menu, TU3)
{
    const std::string output = runMenu("8\n0\n");
    for (const std::string id : {"EN-1 |", "EN-2 |", "LG-1 |", "HY-1 |"})
    {
        EXPECT_TRUE(contains(output, id)) << "missing from report: " << id;
    }
    const std::string summary = after(output, "Requires Attention");
    EXPECT_TRUE(contains(summary, "  EN-2 ("));
    EXPECT_TRUE(contains(summary, "  HY-1 (Unknown)"));
    EXPECT_LT(summary.find("  EN-2 ("), summary.find("  HY-1 ("));
    EXPECT_FALSE(contains(summary, "  EN-1 ("));
    EXPECT_FALSE(contains(summary, "  LG-1 ("));
}

TEST(Menu, TU4)
{
    const std::string output = runMenu("1\n4\n1\n\nEN-1\nEN-3\n\nKept Name\n-1\n5\n\n\n7\nEN-3\n0\n");
    EXPECT_TRUE(contains(output, "Component Type must be 1, 2 or 3"));
    EXPECT_TRUE(contains(output, "must not be empty"));
    EXPECT_TRUE(contains(output, "Component With ID EN-1 Already Exists"));
    EXPECT_TRUE(contains(output, "finite number"));
    EXPECT_TRUE(contains(output, "Engine - EN-3 Added"));
    EXPECT_TRUE(contains(output, "EN-3 | Engine | Kept Name"));
}

TEST(Menu, TU5)
{
    const std::string output = runMenu("1\n1\nEN-3\nNew Engine\n0\n\n\n7\nEN-3\n0\n");
    EXPECT_TRUE(contains(output, "Engine - EN-3 Added"));
    EXPECT_TRUE(contains(after(output, "EN-3 | Engine"), "Status: Unknown"));
}

TEST(Menu, TU6)
{
    const std::string readings = runMenu("2\nEN-1\n\n999\n30\n7\nEN-1\n0\n");
    const std::string view = after(readings, "EN-1 | Engine");
    EXPECT_TRUE(contains(readings, "Must Be a Finite Number"));
    EXPECT_TRUE(contains(view, "temperature: 95.0"));
    EXPECT_TRUE(contains(view, "30.0 psi"));
    const std::string rename = runMenu("3\nEN-1\n\nEngine2\n7\nEN-1\n0\n");
    EXPECT_TRUE(contains(rename, "must not be empty"));
    EXPECT_TRUE(contains(rename, "EN-1 | Engine | Engine2"));
}

TEST(Menu, TU7)
{
    const std::string hours = runMenu("4\nEN-1\n900\n8\n0\n");
    EXPECT_TRUE(contains(hours, "2100.0"));
    EXPECT_TRUE(contains(after(hours, "Requires Attention"), "  EN-1 ("));
    EXPECT_TRUE(contains(runMenu("6\nEN-1\n0\n"), "Landing Cycles Can Only Be Recorded For Landing Gear Type"));
}

TEST(Menu, TU8)
{
    const std::string output = runMenu("6\nLG-1\n5\nLG-1\n0\n");
    EXPECT_TRUE(contains(output, "Service: 10000"));
    const std::string afterService = after(output, "Service Recorded");
    EXPECT_TRUE(contains(afterService, "Cycles Since Service: 0"));
    EXPECT_TRUE(contains(afterService, "Status: Normal"));
}

TEST(Menu, TU9)
{
    const std::string removal = runMenu("9\nLG-1\n9\nLG-1\n0\n");
    EXPECT_TRUE(contains(removal, "Component LG-1 Removed"));
    EXPECT_TRUE(contains(after(removal, "Removed"), "No Component Found For ID: LG-1"));
    EXPECT_TRUE(contains(runMenu("7\n"), "Exiting"));
}
