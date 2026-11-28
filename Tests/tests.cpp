#include <gtest/gtest.h>

#include "EngineComponent.h"
#include "Status.h"
namespace
{
    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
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