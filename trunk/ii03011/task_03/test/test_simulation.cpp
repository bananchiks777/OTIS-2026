#include <gtest/gtest.h>
#include <cmath>
#include <sstream>
#include <stdexcept>
#include "Simulation.h"

TEST(Factory, CreatesRightTypes)
{
    EXPECT_NE(nullptr, dynamic_cast<Model11*>(makePlant(PlantType::Linear, 0.5, 1, 1).get()));
    EXPECT_NE(nullptr, dynamic_cast<Model25*>(makePlant(PlantType::Nonlinear, 0.5, 1, 1).get()));
    EXPECT_NE(nullptr, dynamic_cast<Model39*>(makePlant(PlantType::Integrator, 0.5, 1, 1).get()));
    EXPECT_THROW(makePlant(static_cast<PlantType>(99), 0, 0, 1), std::invalid_argument);
}

TEST(Initial, InitialValuesAreUsed)
{
    SimConfig c;
    c.y0 = 3.0;
    c.u0 = 2.0;
    c.n = 2;
    SimResult r = runSimulation(c);
    EXPECT_EQ(3.0, r.rows.front().y);
    EXPECT_EQ(3.0, r.rows.front().w - r.rows.front().e);   // y(0) = w - e
}

TEST(ModeA, ProducesExactlyNRows)
{
    SimConfig c;
    c.mode = SimMode::FixedSteps;
    c.n = 37;
    SimResult r = runSimulation(c);
    EXPECT_EQ(37u, r.rows.size());
    EXPECT_FALSE(r.settled);
    EXPECT_EQ(0, r.rows.front().k);
    EXPECT_EQ(0.0, r.rows.front().y);
}

TEST(ModeA, InvalidNThrows)
{
    SimConfig c;
    c.n = 0;
    EXPECT_THROW(runSimulation(c), std::invalid_argument);
}

TEST(ModeB, SettlesWithinEps)
{
    SimConfig c;
    c.mode = SimMode::UntilSettled;
    c.kp = 0.5; c.ki = 0.1; c.kd = 0.0;
    c.setpoint = 5.0;
    c.eps = 0.01;
    SimResult r = runSimulation(c);
    EXPECT_TRUE(r.settled);
    EXPECT_LE(std::fabs(r.rows.back().e), 0.01);
    EXPECT_GE(r.settleStep, 0);
}

TEST(ModeB, NotSettledWhenControllerIsOff)
{
    SimConfig c;
    c.mode = SimMode::UntilSettled;
    c.kp = 0; c.ki = 0; c.kd = 0;
    c.setpoint = 1.0;
    c.maxSteps = 20;
    SimResult r = runSimulation(c);
    EXPECT_FALSE(r.settled);
    EXPECT_EQ(20u, r.rows.size());
}

TEST(ModeB, InvalidEpsThrows)
{
    SimConfig c;
    c.mode = SimMode::UntilSettled;
    c.eps = 0.0;
    EXPECT_THROW(runSimulation(c), std::invalid_argument);
}

TEST(Actuator, ControlStaysInLimits)
{
    SimConfig c;
    c.kp = 50; c.ki = 5;
    c.uMin = 0; c.uMax = 3;
    c.n = 50;
    SimResult r = runSimulation(c);
    for (const auto& row : r.rows) {
        EXPECT_LE(row.u, 3.0 + 1e-12);
        EXPECT_GE(row.u, 0.0 - 1e-12);
    }
}

class AllPlants : public ::testing::TestWithParam<PlantType> {};

TEST_P(AllPlants, ReachesReachableSetpoint)
{
    SimConfig c;
    c.plant = GetParam();
    c.setpoint = 2.0;
    c.kp = 0.5; c.ki = 0.1;
    c.mode = SimMode::UntilSettled;
    c.eps = 0.05;
    c.maxSteps = 2000;
    SimResult r = runSimulation(c);
    EXPECT_TRUE(r.settled);
}

INSTANTIATE_TEST_SUITE_P(Plants, AllPlants,
    ::testing::Values(PlantType::Linear, PlantType::Nonlinear, PlantType::Integrator));

TEST(Output, CsvHasHeaderAndRows)
{
    SimConfig c; c.n = 3;
    SimResult r = runSimulation(c);
    std::ostringstream out;
    writeCsv(out, r.rows);
    EXPECT_EQ(0u, out.str().find("k,t,w,y,u,e\n"));
    int lines = 0;
    for (char ch : out.str()) if (ch == '\n') lines++;
    EXPECT_EQ(4, lines);
}

TEST(Output, TableHasHeaderAndRows)
{
    SimConfig c; c.n = 3;
    SimResult r = runSimulation(c);
    std::ostringstream out;
    writeTable(out, r.rows);
    int lines = 0;
    for (char ch : out.str()) if (ch == '\n') lines++;
    EXPECT_EQ(4, lines);
    EXPECT_NE(std::string::npos, out.str().find("k"));
}